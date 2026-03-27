import face_recognition
import cv2
from ament_index_python.packages import get_package_share_directory
import os

def main():
    default_image_path = os.path.join(get_package_share_directory('demo_python_service'), 'resource', 'test1.jpg')
    output_image_path = os.path.join(get_package_share_directory('demo_python_service'), 'resource', 'test1_detected.jpg')
    print(f"path of default image: {default_image_path}")
    
    image = cv2.imread(default_image_path)
    if image is None:
        raise FileNotFoundError(f"Could not read image: {default_image_path}")

    face_locations = face_recognition.face_locations(image,number_of_times_to_upsample=1,model="hog")
    for (top, right, bottom, left) in face_locations:
        cv2.rectangle(image, (left, top), (right, bottom), (0, 255, 0), 2)

    cv2.imwrite(output_image_path, image)
    print(f"detected {len(face_locations)} face(s), output image saved to: {output_image_path}")