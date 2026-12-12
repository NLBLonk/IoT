"""Đánh giá ba mô hình trên cùng một bộ đặc trưng. Không gọi tỷ lệ đồng thuận là accuracy."""
from __future__ import annotations
import numpy as np
from sklearn.ensemble import IsolationForest
from sklearn.svm import OneClassSVM
from sklearn.preprocessing import StandardScaler
from anomaly_guard import TrainingEnvelope

FEATURES = ('temp', 'hum', 'gas', 'vib')

class ThreeModelDetector:
    def __init__(self, epochs=60):
        self.epochs = epochs
        self.scaler = StandardScaler()
        self.iforest = IsolationForest(n_estimators=150, contamination=0.02, random_state=0)
        self.svm = OneClassSVM(kernel='rbf', gamma='scale', nu=0.05)
        self.ae = None
        self.threshold = None
        self.envelope = None

    def fit(self, rows):
        x = np.asarray(rows, dtype=np.float32)
        if x.ndim != 2 or x.shape[1] != len(FEATURES) or len(x) < 10 or not np.isfinite(x).all():
            raise ValueError('Cần >=10 mẫu hữu hạn và đúng 4 đặc trưng')
        self.envelope = TrainingEnvelope.from_samples(x)
        if self.envelope.nearly_constant():
            print("[WARN] Training gan nhu khong doi; bat range guard doc lap, khong goi la ket qua AI")
        z = self.scaler.fit_transform(x).astype(np.float32)
        self.iforest.fit(z)
        self.svm.fit(z)
        # Keras / TensorFlow chỉ chạy trên server; không chạy trên ESP32.
        import tensorflow as tf
        tf.keras.utils.set_random_seed(42)
        self.ae = tf.keras.Sequential([
            tf.keras.layers.Input(shape=(len(FEATURES),)),
            tf.keras.layers.Dense(8, activation='relu'),
            tf.keras.layers.Dense(2, activation='relu'),
            tf.keras.layers.Dense(8, activation='relu'),
            tf.keras.layers.Dense(len(FEATURES)),
        ])
        self.ae.compile(optimizer=tf.keras.optimizers.Adam(learning_rate=0.005), loss='mse')
        self.ae.fit(z, z, epochs=self.epochs, batch_size=min(16, len(z)), verbose=0, shuffle=True)
        reconstruction = self.ae.predict(z, verbose=0)
        train_error = np.mean((z - reconstruction) ** 2, axis=1)
        self.threshold = float(max(np.quantile(train_error, 0.98), 1e-7))
        return self

    def score(self, values):
        x = np.asarray(values, dtype=np.float32).reshape(1, len(FEATURES))
        if not np.isfinite(x).all() or self.ae is None:
            raise ValueError('Dữ liệu không hợp lệ hoặc chưa huấn luyện')
        z = self.scaler.transform(x).astype(np.float32)
        iso_score = float(self.iforest.decision_function(z)[0])
        svm_score = float(self.svm.decision_function(z)[0])
        recon = self.ae.predict(z, verbose=0)
        error = float(np.mean((z - recon) ** 2))
        guard, guard_features = self.envelope.check(x[0]) if self.envelope is not None else (False, [])
        return {
            'range_guard': int(guard), 'guard_features': guard_features,
            'iforest': int(iso_score < 0), 'iforest_score': iso_score,
            'ocsvm': int(svm_score < 0), 'ocsvm_score': svm_score,
            'autoencoder': int(error > self.threshold),
            'reconstruction_mse': error, 'ae_threshold': self.threshold,
        }

    def save(self, prefix='compare_model'):
        """Lưu cả scaler, hai mô hình sklearn và mạng Keras để dùng lại."""
        import joblib
        from pathlib import Path
        base = Path(prefix)
        joblib.dump({'scaler': self.scaler, 'iforest': self.iforest, 'svm': self.svm,
                     'threshold': self.threshold, 'envelope': self.envelope}, str(base) + '.joblib')
        self.ae.save(str(base) + '.keras')

    @classmethod
    def load(cls, prefix='compare_model'):
        """Chỉ nạp tập tin mô hình do chính mình tạo (joblib dùng pickle)."""
        import joblib
        import tensorflow as tf
        from pathlib import Path
        base = Path(prefix)
        state = joblib.load(str(base) + '.joblib')
        detector = cls()
        detector.scaler = state['scaler']
        detector.iforest = state['iforest']
        detector.svm = state['svm']
        detector.threshold = state['threshold']
        detector.envelope = state.get('envelope')
        if detector.envelope is None:
            print('[WARN] Model cu thieu range guard; train lai de co bao ve ngoai mien')
        detector.ae = tf.keras.models.load_model(str(base) + '.keras')
        return detector
