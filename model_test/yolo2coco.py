import os
import json
import cv2

def simple_yolo_to_coco(labels_dir, images_dir, output_json, class_names=None):
    """
    简化的YOLO到COCO转换函数
    
    Args:
        yolo_labels_dir: YOLO标注目录
        images_dir: 图像文件目录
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
            "id": i,
            "name": name,
            "supercategory": "none"
        })
    
    annotation_id = 1
    image_id = 1
    
    # 处理所有图像文件
    for image_file in os.listdir(images_dir):
        if not image_file.lower().endswith(('.jpg', '.jpeg', '.png')):
            continue
            
        image_path = os.path.join(images_dir, image_file)
        print(image_path)
        img = cv2.imread(image_path)
        if img is None:
            continue
            
        height, width = img.shape[:2]
        
        # 添加图像信息
        coco_data["images"].append({
            "id": image_id,
            "file_name": image_file,
            "width": width,
            "height": height
        })
        
        # 处理对应的标注文件
        label_file = os.path.splitext(image_file)[0] + '.txt'
        label_path = os.path.join(labels_dir, label_file)
        
        if os.path.exists(label_path):
            with open(label_path, 'r') as f:
                for line in f:
                    parts = line.strip().split()
                    if len(parts) < 5:
                        continue
                    
                    class_id = int(parts[0])
                    x_center = float(parts[1]) * width
                    y_center = float(parts[2]) * height
                    w = float(parts[3]) * width
                    h = float(parts[4]) * height
                    
                    # 转换为COCO格式
                    x = x_center - w / 2
                    y = y_center - h / 2
                    
                    coco_data["annotations"].append({
                        "id": annotation_id,
                        "image_id": image_id,
                        "category_id": class_id,
                        "bbox": [x, y, w, h],
                        "area": w * h,
                        "iscrowd": 0
                    })
                    annotation_id += 1
        
        image_id += 1
    
    # 保存结果
    with open(output_json, 'w') as f:
        json.dump(coco_data, f, indent=2)
    
    print(f"转换完成! 输出: {output_json}")
    print(f"图像: {len(coco_data['images'])}")
    print(f"标注: {len(coco_data['annotations'])}")
    print(f"类别: {len(coco_data['categories'])}")

# 快速使用示例
if __name__ == "__main__":
    simple_yolo_to_coco(
        labels_dir="/media/tf_data/d2/labels/val-250909",
        images_dir="/media/tf_data/d2/images/val-250909", 
        output_json="/media/tf_data/d2/images/val-250909/coco_annotations_2d.json",
        class_names=["lying_person", "trashcanopen", "animal_feces", "park_bench", "person", "cycle", "rider", "car", "truck", 
                     "unknown", "trashcan", "child", "animal", "traffic_red", "traffic_yellow", "traffic_green", "traffic_off", 
                     "freespace", "plant"]  
        
    )
    