"""Send Telegram notifications from server (worker does not block MQTT callback)."""
import json
import queue
import threading
import urllib.parse
import urllib.request


class TelegramNotifier:
    def __init__(self, token, chat_id):
        if not token or not chat_id:
            raise ValueError('Thieu TELEGRAM_BOT_TOKEN hoac TELEGRAM_CHAT_ID')
        self.token = token
        self.chat_id = chat_id
        self.pending = queue.Queue(maxsize=50)
        self.worker = threading.Thread(target=self._work, daemon=True)
        self.worker.start()

    def notify(self, text):
        try:
            self.pending.put_nowait(text)
        except queue.Full:
            print('Telegram: hang doi day, bo qua tin moi')

    def _work(self):
        while True:
            text = self.pending.get()
            try:
                data = urllib.parse.urlencode({'chat_id': self.chat_id, 'text': text}).encode('utf-8')
                request = urllib.request.Request(
                    f'https://api.telegram.org/bot{self.token}/sendMessage',
                    data=data, method='POST')
                with urllib.request.urlopen(request, timeout=10) as response:
                    body = json.load(response)
                if not body.get('ok'):
                    print('Telegram: API tra ve that bai (kiem tra bot va chat ID)')
                else:
                    print('Telegram: da gui thong bao')
            except Exception as exc:
                # Never print token or full request URL (may expose credentials).
                print('Telegram: loi khi gui:', type(exc).__name__)
            finally:
                self.pending.task_done()
