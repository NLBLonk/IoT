"""Heuristic cảnh báo vượt miền dữ liệu train, độc lập với AI.

Chỉ áp dụng cho 4 tín hiệu đo thô, KHÔNG gọi đây là dự đoán IsolationForest.
Dùng biên min/max + dung sai tương đối và dung sai tối thiểu cho mô phỏng.
"""
import numpy as np

FEATURES_RAW = ('temp', 'hum', 'gas', 'vib')
MIN_MARGIN = np.asarray([2.0, 10.0, 500.0, 500.0], dtype=float)


class TrainingEnvelope:
    def __init__(self, minimum, maximum):
        self.minimum = np.asarray(minimum, dtype=float)
        self.maximum = np.asarray(maximum, dtype=float)
        if self.minimum.shape != (4,) or self.maximum.shape != (4,):
            raise ValueError('Training envelope requires four raw features')

    @classmethod
    def from_samples(cls, rows):
        samples = np.asarray(rows, dtype=float)
        if samples.ndim != 2 or samples.shape[1] < 4 or len(samples) < 10:
            raise ValueError('Cần ít nhất 10 mẫu với 4 đặc trưng gốc')
        if not np.isfinite(samples).all():
            raise ValueError('Có NaN/Inf trong dữ liệu huấn luyện')
        return cls(samples[:, :4].min(axis=0), samples[:, :4].max(axis=0))

    def check(self, raw_values):
        v = np.asarray(raw_values, dtype=float)
        if v.shape != (4,) or not np.isfinite(v).all():
            raise ValueError('Cần 4 giá trị hữu hạn')
        margin = np.maximum(0.25 * (self.maximum - self.minimum), MIN_MARGIN)
        outside = (v < self.minimum - margin) | (v > self.maximum + margin)
        return bool(outside.any()), [FEATURES_RAW[i] for i in range(4) if outside[i]]

    def nearly_constant(self):
        return bool(np.all((self.maximum - self.minimum) < MIN_MARGIN / 2.0))
