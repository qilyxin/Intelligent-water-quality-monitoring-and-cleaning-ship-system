#!/usr/bin/env python3
import rospy
import numpy as np
import serial
from sensor_msgs.msg import PointCloud2
import sensor_msgs.point_cloud2 as pc2

class DistanceMonitor:
    def __init__(self):
        # 获取串口参数
        port = rospy.get_param('~serial_port', '/dev/ttyUSB0')
        baudrate = rospy.get_param('~serial_baud', 9600)
        
        # 初始化串口连接
        try:
            self.ser = serial.Serial(port=port, baudrate=baudrate, timeout=1)
            rospy.loginfo(f"Serial port {port} opened successfully")
        except Exception as e:
            rospy.logerr(f"Failed to open serial port: {str(e)}")
            self.ser = None

        # 获取距离阈值
        self.near_thresh = rospy.get_param('~near_threshold', 0.4)
        self.far_thresh = rospy.get_param('~far_threshold', 12.0)

        # 订阅点云话题
        rospy.Subscriber('/camera/depth/points', PointCloud2, self.cloud_callback)

    def send_serial_command(self, command):
        """发送串口命令"""
        if self.ser and self.ser.is_open:
            try:
                self.ser.write(command.encode())
                self.ser.flush()
            except Exception as e:
                rospy.logerr(f"Serial write error: {str(e)}")

    def cloud_callback(self, cloud_msg):
        # 获取中心点坐标
        center_u = cloud_msg.width // 2
        center_v = cloud_msg.height // 2
        
        # 修正UV边界
        center_u = max(0, min(cloud_msg.width - 1, center_u))
        center_v = max(0, min(cloud_msg.height - 1, center_v))
        
        # 提取中心点数据
        points = pc2.read_points(
            cloud_msg,
            field_names=("x", "y", "z"),
            skip_nans=False,
            uvs=[(center_u, center_v)]
        )
        
        for p in points:
            if not (np.isnan(p[2]) or p[2] <= 0):
                distance = np.sqrt(p[0]​**​2 + p[1]​**​2 + p[2]​**​2)
                
                if distance < self.near_thresh:
                    self.send_serial_command('2')
                    rospy.logwarn("DANGER! Sending serial command 1. Distance: %.2f meters", distance)
                elif distance > self.far_thresh:
                    rospy.logwarn("WARNING! Object too FAR: %.2f meters", distance)
                else:
                    rospy.loginfo("Normal distance: %.2f meters", distance)
            else:
                    rospy.logwarn("DANGER! Invalid depth data")

if __name__ == '__main__':
    rospy.init_node('pointcloud_measure')
    monitor = DistanceMonitor()
    rospy.spin()
    # 关闭串口连接
    if monitor.ser and monitor.ser.is_open:
        monitor.ser.close()