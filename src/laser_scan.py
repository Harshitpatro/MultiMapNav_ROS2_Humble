import rclpy
from rclpy.node import Node
from sensor_msgs.msg import LaserScan
from geometry_msgs.msg import Twist
from nav_msgs.msg import Odometry
import math


class LaserScanSubscriber(Node):
    def __init__(self):
        super().__init__('laser_scan_subscriber')

        self.subscription = self.create_subscription(
            LaserScan,
            '/scan',
            self.laser_callback,
            10
        )
        self.subscription = self.create_subscription(
            Odometry,
            '/odom',
            self.odom_callback,
            10
        )

        # ✅ FIXED NAME
        self.processed_scan_pub = self.create_publisher(
            LaserScan,
            '/processed_scan',
            10
        )

        self.get_logger().info('LaserScan Subscriber Node has been started')
        self.last_x = None
        self.last_y = None
        self.travelled_distance = 0.0
        self.latest_scan = None
    def laser_callback(self, msg):
        filter_scan = LaserScan()
        filter_scan.header = msg.header

        # min_angle = -math.pi / 4
        # max_angle = math.pi / 4

        # start_index = int((min_angle - msg.angle_min) / msg.angle_increment)
        # end_index = int((max_angle - msg.angle_min) / msg.angle_increment)

        # start_index = max(0, start_index)
        # end_index = min(len(msg.ranges) - 1, end_index)

        # filter_scan.ranges = msg.ranges[start_index:end_index + 1]

        # if msg.intensities:
        #     filter_scan.intensities = msg.intensities[start_index:end_index + 1]

        filter_scan.angle_min = msg.angle_min
        filter_scan.angle_max = msg.angle_max
        filter_scan.angle_increment = msg.angle_increment
        filter_scan.time_increment = msg.time_increment
        filter_scan.scan_time = msg.scan_time
        filter_scan.range_min = msg.range_min
        filter_scan.range_max = msg.range_max
        filter_scan.ranges = list(msg.ranges)
        filter_scan.intensities = list(msg.intensities) if msg.intensities else []  
        for i in range(len(filter_scan.ranges)):
            angle= msg.angle_min + i * msg.angle_increment
            front = (-math.pi / 4 <= angle <= math.pi / 4)
            back = (angle >= 3 * math.pi / 4 or angle <= -3 * math.pi / 4)
            if not (front or back):
                filter_scan.ranges[i] = float('inf')
                filter_scan.intensities[i] = float('inf') if filter_scan.intensities else []
        self.processed_scan_pub.publish(filter_scan)
    def odom_callback(self, msg):
        x = msg.pose.pose.position.x
        y = msg.pose.pose.position.y

        if self.last_x is None :
            self.last_x = x
            print(self.last_x)
            self.last_y = y
            print(self.last_y)
            return 
        dx = x - self.last_x
        dy = y - self.last_y
        distance = math.sqrt(dx * dx + dy * dy)
        self.travelled_distance += distance
        self.last_x = x
        self.last_y = y
        if self.travelled_distance >= 5.0:
            self.get_logger().info(f'Travelled distance: {self.travelled_distance:.2f} meters')
            self.get_logger().info(f'at location x: {x:.2f}, y: {y:.2f}')
            
            # if self.latest_scan:
            #     latest_scan = self.latest_scan(self.processed_scan_pub)
            #     self.scan_pub.publish(latest_scan)

            #     self.get_logger().info(f'Latest LaserScan ranges: {self.latest_scan.ranges}')
                
            self.travelled_distance = 0.0

def main(args=None):
    rclpy.init(args=args)
    node = LaserScanSubscriber()

    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()
