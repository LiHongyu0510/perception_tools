import json
import os
import numpy as np
from pycocotools.coco import COCO
from pycocotools.cocoeval import COCOeval
import matplotlib.pyplot as plt
import cv2
from tqdm import tqdm

def robust_rotated_rect_iou(rect1, rect2, epsilon=1e-6):
    """
    增强版的旋转矩形IOU计算，处理各种边界情况
    
    Args:
        rect1: 第一个旋转矩形
        rect2: 第二个旋转矩形
        epsilon: 小量，避免除零错误
        
    Returns:
        iou: 交并比
    """
    try:
        # 计算交集
        intersection_result, intersection_points = cv2.rotatedRectangleIntersection(rect1, rect2)
        
        intersection_area = 0.0
        
        if intersection_result == cv2.INTERSECT_NONE:
            intersection_area = 0.0
        elif intersection_result in [cv2.INTERSECT_PARTIAL, cv2.INTERSECT_FULL]:
            if intersection_points is not None and len(intersection_points) >= 3:
                # 确保点是顺时针或逆时针顺序
                intersection_area = abs(cv2.contourArea(intersection_points.astype(np.float32)))
            else:
                intersection_area = 0.0
        
        # 计算矩形面积
        area1 = rect1[1][0] * rect1[1][1]
        area2 = rect2[1][0] * rect2[1][1]
        
        # 计算并集面积
        union_area = area1 + area2 - intersection_area
        
        # 避免除零错误
        if union_area < epsilon:
            return 0.0
        
        iou = intersection_area / union_area
        
        # 确保IOU在[0, 1]范围内
        return max(0.0, min(1.0, iou))
        
    except Exception as e:
        print(f"计算IOU时出错: {e}")
        return 0.0


class DetectionEvaluator:
    def __init__(self, gt_annotation_path, output_dir='./results'):
        """
        初始化检测评估器
        
        Args:
            gt_annotation_path: 真值标注文件路径 (COCO格式)
            output_dir: 结果保存目录
        """
        self.gt_annotation_path = gt_annotation_path
        self.output_dir = output_dir
        self.coco_gt = COCO(gt_annotation_path)
        
        # 创建输出目录
        os.makedirs(output_dir, exist_ok=True)
    
    def generate_detection_visualization(self, image_dir, result_file, max_images=10):
        """
        生成检测结果可视化
        
        Args:
            image_dir: 图像目录
            result_file: 检测结果文件
            output_dir: 可视化结果保存目录
            max_images: 最大可视化图像数量
        """
        vis_dir = os.path.join(self.output_dir, 'visualizations')
        os.makedirs(vis_dir, exist_ok=True)
        
        # 加载检测结果
        with open(result_file, 'r') as f:
            detections = json.load(f)
        
        # 按图像分组检测结果
        image_detections = {}
        for det in detections:
            img_id = det['image_id']
            if img_id not in image_detections:
                image_detections[img_id] = []
            image_detections[img_id].append(det)
        
        # 可视化前max_images张图像
        visualized = 0
        for img_id, dets in image_detections.items():
            if visualized >= max_images:
                break
                
            # 获取图像信息
            img_info = self.coco_gt.loadImgs(img_id)[0]
            img_path = os.path.join(image_dir, img_info['file_name'])
            
            if not os.path.exists(img_path):
                print(f"图像文件不存在: {img_path}")
                continue

            # 读取图像
            img = cv2.imread(img_path)
            img = cv2.cvtColor(img, cv2.COLOR_BGR2RGB)
            
            # 绘制检测框
            for det in dets:
                bbox = det['bbox']
                score = det['score']
                category_id = det['category_id']

                # 获取类别名称
                category_name = self.coco_gt.loadCats(category_id)[0]['name']
                
                # 绘制边界框
                x, y, w, h = bbox
                x1, y1, x2, y2 = int(x), int(y), int(x + w), int(y + h)
                
                # 随机颜色基于类别ID
                color = plt.cm.Set1(category_id % 9)
                color = [int(c * 255) for c in color[:3]]
                
                cv2.rectangle(img, (x1, y1), (x2, y2), color, 2)
                
                # 添加标签
                label = f"{category_name}: {score:.2f}"
                label_size = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.5, 2)[0]
                cv2.rectangle(img, (x1, y1 - label_size[1] - 10), 
                            (x1 + label_size[0], y1), color, -1)
                cv2.putText(img, label, (x1, y1 - 5), 
                          cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 0, 0), 1)
            
            # 保存可视化结果
            output_path = os.path.join(vis_dir, f"det_{img_id}.png")
            plt.figure(figsize=(12, 8))
            plt.imshow(img)
            plt.axis('off')
            plt.title(f'Detection Results - Image {img_id}')
            plt.tight_layout()
            plt.savefig(output_path, dpi=150, bbox_inches='tight')
            plt.close()
            
            visualized += 1
        
        print(f"可视化结果已保存到: {vis_dir}")
    
    def calculate_custom_metrics(self, result_file, iou_threshold=0.25):
        """
        计算自定义评估指标
        
        Args:
            result_file: 检测结果文件
            iou_threshold: IoU阈值
        """
        # 加载检测结果
        with open(result_file, 'r') as f:
            detections = json.load(f)
        
        # 按类别和图像组织数据
        category_stats = {}
        
        for det in tqdm(detections, desc="计算自定义指标"):
            category_id = det['category_id']
            image_id = det['image_id']
            score = det['score']
            pred_bbox = det['bbox']
            
            if category_id not in category_stats:
                category_stats[category_id] = {
                    'total_predictions': 0,
                    'true_positives': 0,
                    'false_positives': 0
                }
            
            category_stats[category_id]['total_predictions'] += 1
            
            # 获取该图像的真值标注
            gt_ann_ids = self.coco_gt.getAnnIds(imgIds=image_id, catIds=category_id)
            gt_anns = self.coco_gt.loadAnns(gt_ann_ids)
            
            rotation_imu2lidar = np.array([ -3.2037446045314076e-02, 9.9713846215417912e-01, -6.8472544451716785e-02, 
                                -9.9928220200389761e-01, -3.3341294952135253e-02, -1.7984404609454527e-02, 
                                -2.0215904855717899e-02, 6.7847220604188796e-02, 9.9749088810231801e-01 ]).reshape(3,3)
            translation_imu2lidar = np.array([ -2.3046270472315672e-01, 0., -1.1813627519655796e+00]).reshape(3,1)
            imu2lidar = np.concatenate((np.concatenate((rotation_imu2lidar, translation_imu2lidar), axis=1), np.array([0., 0., 0., 1.]).reshape(1,4)), axis=0)
            lidar2imu = np.linalg.inv(imu2lidar)

            max_iou = 0
            for gt_ann in gt_anns:
                gt_bbox = gt_ann['bbox']
                
                boxes_xyz_imu = np.array([gt_bbox[0], gt_bbox[1], gt_bbox[2]]) @ lidar2imu[:3, :3].T
                boxes_xyz_imu += lidar2imu[:3, 3]
                gt_bbox[0] = boxes_xyz_imu[0]
                gt_bbox[1] = boxes_xyz_imu[1]
                gt_bbox[2] = boxes_xyz_imu[2]

                rot_sin = lidar2imu[0, 1]
                rot_cos = lidar2imu[0, 0]
                angle = np.arctan2(rot_sin, rot_cos)    
                gt_bbox[6] -= angle
                
                iou = self.calculate_iou(pred_bbox, gt_bbox)
                max_iou = max(max_iou, iou)
            
            # 根据IoU阈值判断是否为真正例
            if max_iou >= iou_threshold:
                category_stats[category_id]['true_positives'] += 1
            else:
                category_stats[category_id]['false_positives'] += 1
        
        # 计算每个类别的指标
        metrics = {}
        for cat_id, stats in category_stats.items():
            cat_name = self.coco_gt.loadCats(cat_id)[0]['name']
            
            tp = stats['true_positives']
            fp = stats['false_positives']
            total_pred = stats['total_predictions']
            
            precision = tp / (tp + fp) if (tp + fp) > 0 else 0
            recall = tp / len(self.coco_gt.getAnnIds(catIds=cat_id)) if len(self.coco_gt.getAnnIds(catIds=cat_id)) > 0 else 0
            
            metrics[cat_name] = {
                'precision': precision,
                'recall': recall,
                'f1_score': 2 * precision * recall / (precision + recall) if (precision + recall) > 0 else 0,
                'true_positives': tp,
                'false_positives': fp,
                'total_predictions': total_pred
            }
        
        return metrics
    
    @staticmethod
    def calculate_iou(bbox1, bbox2):
        """计算两个边界框的IoU"""
        x1, y1, z1, l1, w1, h1, r1 = bbox1
        x2, y2, z2, l2, w2, h2, r2 = bbox2
        
        # # 计算交集区域
        # inter_x1 = max(x1-l1/2, x2-l2/2)
        # inter_y1 = max(y1-w1/2, y2-w2/2)
        # inter_x2 = min(x1 + l1/2, x2 + l2/2)
        # inter_y2 = min(y1 + w1/2, y2 + w2/2)
        
        # # 计算交集面积
        # inter_area = max(0, inter_x2 - inter_x1) * max(0, inter_y2 - inter_y1)
        
        # # 计算并集面积
        # area1 = w1 * l1
        # area2 = w2 * l2
        # union_area = area1 + area2 - inter_area
        
        # return inter_area / union_area if union_area > 0 else 0
        
        rect1 = ((x1, y1), (l1, w1), r1)
        rect2 = ((x2, y2), (l2, w2), r2)
        return robust_rotated_rect_iou(rect1, rect2)
        

# 使用示例
def main():
    gt_annotation_path = '/media/tf_data/seq11/points/coco_annotations_3d.json'  # 替换为真值标注文件
    result_file = '/media/tf_data/seq11/detection_results_3d.json'  # 替换为结果文件
    image_dir = '/media/tf_data/seq11/points'      # 图像目录，用于可视化
    max_images = 10     # 结果可视化最大输出图像数量

    evaluator = DetectionEvaluator(gt_annotation_path)  # 初始化评估器

    # 计算自定义指标
    print("\n自定义指标:")
    custom_metrics = evaluator.calculate_custom_metrics(result_file)
    for cat_name, metrics in custom_metrics.items():
        print(f"{cat_name}: Precision={metrics['precision']:.3f}, "
              f"Recall={metrics['recall']:.3f}, F1={metrics['f1_score']:.3f}")
    
    # 生成可视化结果 
    # evaluator.generate_detection_visualization(image_dir, result_file, max_images)

if __name__ == "__main__":
    main()