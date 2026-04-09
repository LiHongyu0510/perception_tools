import os
import json
import cv2

def simple_kitti_to_coco(labels_dir, points_dir, output_json, class_names=None):
    """
    简化的kitti到COCO转换函数
    
    Args:
        labels_dir: 标注目录
        points_dir: 点云文件目录
        output_json: 输出JSON文件路径
        class_names: 类别名称列表
    """
    
    coco_data = {
        "images": [],
        "annotations": [],
        "categories": []
    }
    
    # 创建类别
    if class_names is None:
        # 尝试从classes.txt读取
        classes_file = os.path.join(labels_dir, "classes.txt")
        if os.path.exists(classes_file):
            with open(classes_file, 'r') as f:
                class_names = [line.strip() for line in f.readlines()]
        else:
            # 默认类别
            class_names = [f"class_{i}" for i in range(100)]
    
    for i, name in enumerate(class_names):
        coco_data["categories"].append({
            "id": (i+1),
            "name": name,
            "supercategory": "none"
        })
    
    annotation_id = 1
    image_id = 1
    
    # 处理所有文件
    for points_file in os.listdir(points_dir):
        if not points_file.lower().endswith(('.bin')):
            continue
            
        file_path = os.path.join(points_dir, points_file)
        print(file_path)
        
        # 添加信息
        coco_data["images"].append({
            "id": image_id,
            "file_name": points_file,
        })
        
        # 处理对应的标注文件
        label_file = os.path.splitext(points_file)[0] + '.txt'
        label_path = os.path.join(labels_dir, label_file)
        
        if os.path.exists(label_path):
            with open(label_path, 'r') as f:
                for line in f:
                    parts = line.strip().split()
                    if len(parts) < 8:
                        continue
                    
                    x_center = float(parts[0])
                    y_center = float(parts[1])
                    z_center = float(parts[2])
                    length = float(parts[3])
                    width = float(parts[4])
                    height = float(parts[5])
                    angle = float(parts[6])
                    class_id = class_names.index(parts[7])+1
                    if class_id == 4:
                        class_id = 1
                    
                    coco_data["annotations"].append({
                        "id": annotation_id,
                        "image_id": image_id,
                        "category_id": class_id,
                        "bbox": [x_center, y_center, z_center, length, width, height, angle],
                        "area": length * width,
                        "iscrowd": 0
                    })
                    annotation_id += 1
        
        image_id += 1
    
    # 保存结果
    with open(output_json, 'w') as f:
        json.dump(coco_data, f, indent=2)
    
    print(f"转换完成! 输出: {output_json}")
    print(f"点云: {len(coco_data['images'])}")
    print(f"标注: {len(coco_data['annotations'])}")
    print(f"类别: {len(coco_data['categories'])}")

# 快速使用示例
if __name__ == "__main__":
    simple_kitti_to_coco(
        labels_dir="/media/tf_data/seq11/labels",
        points_dir="/media/tf_data/seq11/points", 
        output_json="/media/tf_data/seq11/points/coco_annotations_3d.json",
        class_names=["Car", "Pedestrian", "BicycleRider", "Truck"]  
        
    )
    