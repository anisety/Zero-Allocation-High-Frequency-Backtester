#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/numpy.h>
#include <fstream>
#include <string>
#include <vector>
#include <memory>
#include <cassert>

namespace py = pybind11;

struct TickEvent {
    int64_t timestamp;
    double price;
    double volume;
};

struct OrderEvent {
    enum class Side : int { BUY = 1, SELL = -1 };
    Side side;
    double price;
    double volume;
    int64_t timestamp;
};

class Backtester {
public:
    Backtester() : ticks_(nullptr), capacity_(0), size_(0), orders_(nullptr), order_capacity_(0), order_size_(0) {}
    ~Backtester() { delete[] ticks_; delete[] orders_; }

    bool load_csv(const std::string& path, size_t max_rows = 10'000'000) {
        std::ifstream in(path);
        if (!in.is_open())
            return false;

        // pre-allocate arena before reading
        delete[] ticks_;
        capacity_ = max_rows;
        ticks_ = new TickEvent[capacity_];
        size_ = 0;

        std::string line;
        // Skip header if present
        if (std::getline(in, line)) {
            if (line.rfind("timestamp", 0) == 0 || line.rfind("time", 0) == 0) {
                // header line consumed
            } else {
                parse_csv_line(line);
            }
        }

        while (std::getline(in, line) && size_ < capacity_) {
            parse_csv_line(line);
        }

        // Pre-allocate order buffer to avoid heap allocations during run
        if (!orders_) {
            order_capacity_ = 1'000'000;
            orders_ = new OrderEvent[order_capacity_];
            order_size_ = 0;
        }

        return true;
    }

    void run(py::object strategy, size_t start = 0, size_t end = SIZE_MAX) {
        if (!ticks_) {
            throw std::runtime_error("No data loaded");
        }
        if (start >= size_) return;
        end = std::min(end, size_);
        
        py::gil_scoped_acquire acquire;

        for (size_t i = start; i < end; ++i) {
            const TickEvent* t = &ticks_[i];
            // Strategy callback with price/volume.
            // User can override on_tick in Python.
            strategy.attr("on_tick")(t->price, t->volume);
        }
    }

    void submit_order(const OrderEvent& o) {
        if (order_size_ >= order_capacity_) return;
        orders_[order_size_++] = o;
    }

    py::list order_book() const {
        py::list out;
        for (size_t i = 0; i < order_size_; ++i) {
            const OrderEvent& o = orders_[i];
            py::dict entry;
            entry["side"] = (o.side == OrderEvent::Side::BUY) ? "BUY" : "SELL";
            entry["price"] = o.price;
            entry["volume"] = o.volume;
            entry["timestamp"] = o.timestamp;
            out.append(entry);
        }
        return out;
    }

    size_t size() const { return size_; }

    uintptr_t get_ticks_ptr() const {
        return reinterpret_cast<uintptr_t>(ticks_);
    }

    size_t get_tick_count() const {
        return size_;
    }

private:
    void parse_csv_line(const std::string& line) {
        // ideal: no allocations in runtime execute path.
        const char* s = line.c_str();
        char* end;
        int64_t ts = std::strtoll(s, &end, 10);
        if (end == s) return;
        double price = std::strtod(end + 1, &end);
        if (end == s) return;
        double volume = std::strtod(end + 1, &end);

        if (size_ < capacity_) {
            ticks_[size_].timestamp = ts;
            ticks_[size_].price = price;
            ticks_[size_].volume = volume;
            ++size_;
        }
    }

    TickEvent* ticks_;
    size_t capacity_;
    size_t size_;

    OrderEvent* orders_;
    size_t order_capacity_;
    size_t order_size_;
};

PYBIND11_MODULE(hft_backtester, m) {
    py::class_<TickEvent>(m, "TickEvent", py::buffer_protocol())
        .def_readonly("timestamp", &TickEvent::timestamp)
        .def_readonly("price", &TickEvent::price)
        .def_readonly("volume", &TickEvent::volume);

    py::class_<OrderEvent>(m, "OrderEvent")
        .def(py::init<OrderEvent::Side, double, double, int64_t>())
        .def_readwrite("side", &OrderEvent::side)
        .def_readwrite("price", &OrderEvent::price)
        .def_readwrite("volume", &OrderEvent::volume)
        .def_readwrite("timestamp", &OrderEvent::timestamp);

    py::enum_<OrderEvent::Side>(m, "Side")
        .value("BUY", OrderEvent::Side::BUY)
        .value("SELL", OrderEvent::Side::SELL)
        .export_values();

    py::class_<Backtester>(m, "Backtester")
        .def(py::init<>())
        .def("load_csv", &Backtester::load_csv, py::arg("path"), py::arg("max_rows") = 10'000'000)
        .def("run", &Backtester::run, py::arg("strategy"), py::arg("start") = 0, py::arg("end") = SIZE_MAX)
        .def("submit_order", &Backtester::submit_order)
        .def("order_book", &Backtester::order_book)
        .def("size", &Backtester::size)
        .def("get_ticks_ptr", &Backtester::get_ticks_ptr)
        .def("get_tick_count", &Backtester::get_tick_count);

    m.doc() = "Hybrid C++/Python event-driven HFT backtester";
}
