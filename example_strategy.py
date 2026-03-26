import os
from hft_backtester import Backtester, OrderEvent, Side

class SmaCrossoverStrategy:
    def __init__(self, fast=5, slow=20):
        self.fast = fast
        self.slow = slow
        self.prices = []
        self.position = 0
        self.fast_sum = 0.0
        self.slow_sum = 0.0
        self.prev_fast = None
        self.prev_slow = None

    def on_tick(self, price: float, volume: float, raw_view=None):
        # raw_view is a memoryview of TickEvent for zero-copy access if needed.
        self.prices.append(price)
        self.fast_sum += price
        self.slow_sum += price

        if len(self.prices) > self.fast:
            self.fast_sum -= self.prices[-self.fast - 1]
        if len(self.prices) > self.slow:
            self.slow_sum -= self.prices[-self.slow - 1]

        if len(self.prices) < self.slow:
            return

        fast_avg = self.fast_sum / self.fast
        slow_avg = self.slow_sum / self.slow

        if self.prev_fast is not None and self.prev_slow is not None:
            if self.prev_fast <= self.prev_slow and fast_avg > slow_avg:
                if self.position <= 0:
                    self.position = 1
                    print(f"BUY at {price:.4f} vol={volume:.4f}")
            elif self.prev_fast >= self.prev_slow and fast_avg < slow_avg:
                if self.position >= 0:
                    self.position = -1
                    print(f"SELL at {price:.4f} vol={volume:.4f}")

        self.prev_fast = fast_avg
        self.prev_slow = slow_avg


if __name__ == "__main__":
    base_dir = os.path.dirname(__file__)
    csv_path = os.path.join(base_dir, "sample_ticks.csv")

    bt = Backtester()
    ok = bt.load_csv(csv_path, max_rows=50000)
    if not ok:
        raise SystemError("Failed to load sample_ticks.csv")

    strat = SmaCrossoverStrategy(fast=5, slow=15)
    bt.run(strat)

    print("Data points processed:", bt.size())
    print("Orders:", bt.order_book())
