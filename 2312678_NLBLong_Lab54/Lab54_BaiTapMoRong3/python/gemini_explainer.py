"""Giải thích cảnh báo: chỉ gửi thông số tối thiểu lên Gemini; không gửi API key qua MQTT."""
from __future__ import annotations
import os
import re
import unicodedata
import requests

DEFAULT_MODEL = 'gemini-2.5-flash'  # Có thể thay qua --gemini-model khi API thay đổi.


def build_prompt(d, score, source="ISOLATION_FOREST"):
    # Giới hạn nội dung chỉ còn số liệu; không đưa prompt từ MQTT thẳng đến LLM.
    detector = ('cảnh báo do ngưỡng ngoài miền huấn luyện (Range Guard), không phải điểm AI'
                if source == 'RANGE_GUARD' else
                'cảnh báo từ IsolationForest')
    return ("Bạn là trợ lý kỹ thuật phân tích dấu hiệu bất thường thiết bị IoT. "
            "Viết bằng tiếng Việt, tối đa 120 ký tự, không khẳng định nguyên nhân chắc chắn. "
            "Nêu dấu hiệu nổi bật và gợi ý kiểm tra an toàn; nếu khí tăng, tránh hành động gây tia lửa. "
            f"Nhiệt độ={float(d['temp']):.1f}°C; độ ẩm={float(d['hum']):.1f}%; "
            f"khí ADC={float(d['gas']):.0f}/4095; rung ADC={float(d['vib']):.0f}/4095; "
            f"Nguồn phát hiện: {detector}. IsolationForest score={float(score):+.3f}. "
            "Đây chỉ là dữ liệu mô phỏng và cảnh báo sơ bộ.")


def clean_text(s, limit=116):
    # Thiết bị chỉ hiển thị một dòng 16 ký tự ở mỗi thời điểm.
    # LCD1602 trong Wokwi không hiển thị ổn định tiếng Việt Unicode.
    ascii_text = unicodedata.normalize('NFD', str(s)).replace('đ', 'd').replace('Đ', 'D')
    ascii_text = ''.join(c for c in ascii_text if not unicodedata.combining(c))
    return re.sub(r'\s+', ' ', ascii_text).strip()[:limit]


def explain_with_gemini(d, score, *, source="ISOLATION_FOREST", api_key=None, model=DEFAULT_MODEL, requester=None):
    key = api_key or os.getenv('GEMINI_API_KEY')
    if not key:
        raise RuntimeError('Thiếu GEMINI_API_KEY; không gọi Gemini')
    if not re.fullmatch(r'[a-zA-Z0-9_.-]+', model):
        raise ValueError('Tên model không hợp lệ')
    post = requester or requests.post
    url = f'https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent'
    payload = {
        'contents': [{'parts': [{'text': build_prompt(d, score, source)}]}],
        'generationConfig': {'temperature': 0.2, 'maxOutputTokens': 160},
    }
    response = post(url, headers={'x-goog-api-key': key, 'Content-Type': 'application/json'},
                    json=payload, timeout=15)
    response.raise_for_status()
    parts = response.json()['candidates'][0]['content']['parts']
    text = ' '.join(p.get('text', '') for p in parts)
    text = clean_text(text)
    if not text: raise RuntimeError('Gemini không trả về nội dung văn bản')
    return text
