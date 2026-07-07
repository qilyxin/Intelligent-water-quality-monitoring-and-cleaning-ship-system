# test_new.py
from ultralytics import YOLO
import cv2
import torch
from usart import SerialSender
import time

class Config:
    # 硬件配置
    CAM_INDEX = 1          # 外接摄像头索引（Windows可能需要设为1）
    USE_DSHOW = True       # Windows系统需要设为True
    
    # 模型参数
    MODEL_PATH = r"F:\ultralytics-main\ultralytics-main\boat\best.pt"
    CONFIDENCE = 0.5       # 置信度阈值
    TARGET_CLASSES = ["bottle", "leaves""twig""fruit""algae""plastic"]  # 目标检测类别
    
    # 性能配置
    SERIAL_COOLDOWN = 2.0  # 串口发送冷却时间（秒）
    PRINT_INTERVAL = 0.5   # 终端状态打印间隔
    SHOW_FPS = True        # 显示实时FPS

def main():
    # 初始化模型
    device = "cuda" if torch.cuda.is_available() else "cpu"
    model = YOLO(Config.MODEL_PATH).to(device)
    
    # 构建类别映射
    class_mapping = {name.lower(): idx for idx, name in model.names.items()}
    valid_classes = []
    for cls in Config.TARGET_CLASSES:
        if cls.lower() in class_mapping:
            valid_classes.append(class_mapping[cls.lower()])
        else:
            print(f"警告: 类别 '{cls}' 不存在于模型中，已忽略")
    
    if not valid_classes:
        raise ValueError("没有有效的检测类别，请检查配置")

    # 初始化摄像头
    if Config.USE_DSHOW and cv2.__version__.startswith("3.4"):
        cap = cv2.VideoCapture(Config.CAM_INDEX, cv2.CAP_DSHOW)
    else:
        cap = cv2.VideoCapture(Config.CAM_INDEX)
    
    if not cap.isOpened():
        raise RuntimeError("无法打开摄像头，请检查：\n"
                          "1. 摄像头是否正确连接\n"
                          "2. 索引号是否正确\n"
                          "3. 是否被其他程序占用")

    # 初始化视频写入器
    frame_size = (int(cap.get(3)), int(cap.get(4)))
    fourcc = cv2.VideoWriter_fourcc(*"mp4v")
    out = cv2.VideoWriter("output.mp4", fourcc, 30, frame_size)

    # 初始化串口
    serial = SerialSender()
    
    # 状态变量
    last_print = time.time()
    last_trigger = 0
    frame_count = 0

    try:
        while cap.isOpened():
            start_time = time.time()
            ret, frame = cap.read()
            if not ret:
                print("视频流结束")
                break

            # 执行推理
            results = model.predict(
                frame,
                conf=Config.CONFIDENCE,
                classes=valid_classes,
                verbose=False  # 禁用内置输出
            )

            # 处理检测结果
            detected = False
            for result in results:
                for box in result.boxes:
                    # 转换为Python标量值（关键修复）
                    confidence = box.conf.item()  # 将Tensor转为float
                    class_id = int(box.cls.item())  # 将Tensor转为int
                    
                    # 绘制检测框
                    x1, y1, x2, y2 = map(int, box.xyxy[0].tolist())
                    cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 255, 0), 2)
                    cv2.putText(frame, 
                               f"{model.names[class_id]} {confidence:.2f}",
                               (x1, y1-10), 
                               cv2.FONT_HERSHEY_SIMPLEX, 
                               0.7, (0, 255, 0), 2)
                    detected = True

            # 控制台输出管理
            current_time = time.time()
            if current_time - last_print >= Config.PRINT_INTERVAL:
                fps = frame_count / (current_time - last_print)
                print(f"[状态] FPS: {fps:.1f} | 检测状态: {'触发' if detected else '空闲'}")
                last_print = current_time
                frame_count = 0
            frame_count += 1

            # 串口触发控制
            if detected and (current_time - last_trigger) >= Config.SERIAL_COOLDOWN:
                serial.send_data()
                print(f"[串口] 发送触发信号 (冷却时间: {Config.SERIAL_COOLDOWN}s)")
                last_trigger = current_time

            # 显示性能信息
            if Config.SHOW_FPS:
                fps = 1 / (time.time() - start_time)
                cv2.putText(frame, 
                           f"FPS: {fps:.1f}", 
                           (10, 30),
                           cv2.FONT_HERSHEY_SIMPLEX, 
                           0.7, (0, 0, 255), 2)

            # 显示画面
            cv2.imshow("智能检测系统", frame)
            out.write(frame)

            if cv2.waitKey(1) & 0xFF == ord("q"):
                print("用户主动终止")
                break

    finally:
        # 资源清理
        cap.release()
        out.release()
        cv2.destroyAllWindows()
        serial.close()
        print("系统资源已释放")

if __name__ == "__main__":
    main()