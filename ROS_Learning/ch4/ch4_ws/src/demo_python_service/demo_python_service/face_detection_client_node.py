import rclpy
from rclpy.node import Node
from ch4_interfaces.srv import FaceDetector
import cv2
from ament_index_python.packages import get_package_share_directory
from cv_bridge import CvBridge
import os
from rcl_interfaces.msg import Parameter, ParameterValue, ParameterType
from rcl_interfaces.srv import SetParameters

class FaceDetectionClientNode(Node):
    def __init__(self):
        super().__init__('face_detection_client_node')
        # self.srv = self.create_service(FaceDetector, 'detect_faces', self.detect_faces_callback)
        self.bridge = CvBridge()
        self.default_image_path = os.path.join(get_package_share_directory('demo_python_service'), 'resource', 'test1.jpg')
        self.output_image_path = os.path.join(get_package_share_directory('demo_python_service'), 'resource', 'test1_detected.jpg')
        self.client = self.create_client(FaceDetector, 'detect_faces')
        self.image = cv2.imread(self.default_image_path)
        self.get_logger().info("Face Detection Client Node has been started.")

    def call_set_parameters(self, parameters):
        update_param_client = self.create_client(SetParameters, '/face_detection_node/set_parameters')
        while update_param_client.wait_for_service(timeout_sec=1.0) == False:
            self.get_logger().info('Service not available, waiting again...')
        
        request = SetParameters.Request()
        request.parameters = parameters

        future = update_param_client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        response = future.result()
        return response
    
    def update_detection_model(self, model='hog'):
        """Update the detection model parameter on the face detection node."""
        param = Parameter()
        param.name = 'model'
        """Set the parameter type and value. Assuming the parameter is of type string and accepts values like 'hog' or 'cnn'."""
        param_value = ParameterValue()
        param_value.type = ParameterType.PARAMETER_STRING
        param_value.string_value = model
        param.value = param_value
        """Call the set_parameters service to update the parameter on the face detection node."""
        response = self.call_set_parameters([param])
        if response is None or not response.results:
            self.get_logger().error("Failed to update detection model: empty response.")
            return
        result = response.results[0]
        if result.successful:
            self.get_logger().info(f"Detection model updated to: {model}")
        else:
            self.get_logger().error(f"Failed to update detection model: {result.reason}")

    def send_request(self):
        while self.client.wait_for_service(timeout_sec=1.0) == False:
            self.get_logger().info('Service not available, waiting again...')

        request = FaceDetector.Request()
        if self.image is None:
            self.get_logger().error(f"Failed to read input image: {self.default_image_path}")
            return
        request.image = self.bridge.cv2_to_imgmsg(self.image, encoding='bgr8')
        
        future = self.client.call_async(request)
        rclpy.spin_until_future_complete(self, future)
        response = future.result()
        if response is None:
            self.get_logger().error('Service call failed.')
            return
        self.get_logger().info(f"Received response: {response.face_count} faces detected, {response.use_time:.2f} seconds taken.")
        self.show_response(response)

    def show_response(self,response):
        for i in range(response.face_count):
            top = response.top[i]
            right = response.right[i]
            bottom = response.bottom[i]
            left = response.left[i]
            cv2.rectangle(self.image, (left, top), (right, bottom), (0, 255, 0), 2)
        cv2.imwrite(self.output_image_path, self.image)
        self.get_logger().info(f"Output image with detected faces saved to: {self.output_image_path}")

def main():
    rclpy.init()
    node = FaceDetectionClientNode()
    node.update_detection_model('hog')
    node.send_request()
    node.destroy_node()
    rclpy.shutdown()