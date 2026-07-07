# usart.py
import serial
import threading
import time

class SerialSender:
    def __init__(self):
        self.port = "/dev/ttyUSB0 "      # 串口号（与设备管理器一致）
        self.baudrate = 9600    # 波特率
        self._ser = None
        self._lock = threading.Lock()
        self.connect()

    def connect(self):
        """初始化串口连接"""
        try:
            self._ser = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=1
            )
            print(f"[串口] 成功连接到 {self.port}")
        except Exception as e:
            print(f"[串口] 连接失败: {str(e)}")
            self._ser = None

    def send_data(self):
        """线程安全的数据发送方法"""
        if not self._ser or not self._ser.is_open:
            return

        def _send():
            with self._lock:
                try:
                    self._ser.write(b"1\n")  # 发送二进制指令
                    # 非阻塞读取返回数据
                    if self._ser.in_waiting > 0:
                        response = self._ser.read_all().decode().strip()
                        print(f"[串口] 收到响应: {response}")
                except Exception as e:
                    print(f"[串口] 通信错误: {str(e)}")
                    self.close()
                    self.connect()

        threading.Thread(target=_send, daemon=True).start()

    def close(self):
        """安全关闭串口"""
        if self._ser and self._ser.is_open:
            self._ser.close()
            print("[串口] 连接已关闭")

    def __del__(self):
        self.close()