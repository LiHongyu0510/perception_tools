import json
import os
import numpy as np
from pycocotools.coco import COCO
from pycocotools.cocoeval import COCOeval
import matplotlib.pyplot as plt
import cv2
from tqdm import tqdm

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
        
    def save_detection_results(self, detections, result_file='detection_results.json'):
        """
        保存检测结果到JSON文件 (COCO格式)
        
        Args:
            detections: 检测结果列表，每个元素为字典，包含:
                - image_id: 图像文件ID
                - category_id: 类别ID
                - bbox: [x, y, width, height]
                - score: 置信度
            result_file: 结果文件名
        """
        result_path = os.path.join(self.output_dir, result_file)
        
        # 确保检测结果格式正确
        formatted_results = []
        for det in detections:
            formatted_det = {
                'image_id': int(det['image_id']),
                'category_id': int(det['category_id']),
                'bbox': [float(x) for x in det['bbox']],
                'score': float(det['score'])
            }
            formatted_results.append(formatted_det)
        
        with open(result_path, 'w') as f:
            json.dump(formatted_results, f, indent=2)
        
        print(f"检测结果已保存到: {result_path}")
        return result_path
    
    def evaluate_coco(self, result_file):
        """
        使用COCO评估API进行评估
        
        Args:
            result_file: 检测结果文件路径
        """
        # 加载检测结果
        coco_dt = self.coco_gt.loadRes(result_file)
        
        # 创建评估器
        coco_eval = COCOeval(self.coco_gt, coco_dt, 'bbox')
        
        # 执行评估
        coco_eval.evaluate()
        coco_eval.accumulate()
        coco_eval.summarize()
        
        return coco_eval
    
    def generate_detection_visualization(self, image_dir, result_file, max_images=10):
        """
        生成检测结果可视化
        
        Args:
            image_dir: 图像目录
            result_file: 检测结果文件
            output_dir: 可视化结果保存目录
            max_images: 最大可视化图像数量
        """
        vis_dir = os.path.join(self.output_dir, 'visualizations_2d')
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
    
    def calculate_custom_metrics(self, result_file, iou_threshold=0.5):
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
            
            # 计算与所有真值的IoU
            max_iou = 0
            for gt_ann in gt_anns:
                gt_bbox = gt_ann['bbox']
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
        x1, y1, w1, h1 = bbox1
        x2, y2, w2, h2 = bbox2
        
        # 计算交集区域
        inter_x1 = max(x1, x2)
        inter_y1 = max(y1, y2)
        inter_x2 = min(x1 + w1, x2 + w2)
        inter_y2 = min(y1 + h1, y2 + h2)
        
        # 计算交集面积
        inter_area = max(0, inter_x2 - inter_x1) * max(0, inter_y2 - inter_y1)
        
        # 计算并集面积
        area1 = w1 * h1
        area2 = w2 * h2
        union_area = area1 + area2 - inter_area
        
        return inter_area / union_area if union_area > 0 else 0

# 使用示例
def main():
    gt_annotation_path = '/media/tf_data/d2/images/val-250909/coco_annotations_2d.json'  # 替换为真值标注文件
    result_file = '/media/tf_data/d2/detection_results_2d.json'  # 替换为结果文件
    image_dir = '/media/tf_data/d2/images/val-250909'      # 图像目录，用于可视化
    max_images = 10     # 结果可视化最大输出图像数量
    
    evaluator = DetectionEvaluator(gt_annotation_path)  # 初始化评估器
    
    # with open(result_file, 'r') as fcc_file:
    #     detections = json.load(fcc_file)
    # for i in detections:  
    #     print(i)
        
    # # 示例：模拟检测结果 (在实际使用中替换为您的模型输出)
    # sample_detections = []
    # for i in range(100):  # 假设有100个检测结果
    #     detection = {
    #         'image_id': np.random.randint(1, 100),
    #         'category_id': np.random.randint(1, 10),
    #         'bbox': [np.random.uniform(0, 600), np.random.uniform(0, 400), 
    #                 np.random.uniform(50, 150), np.random.uniform(50, 150)],
    #         'score': np.random.uniform(0.5, 1.0)
    #     }
    #     sample_detections.append(detection)
        
    # 保存检测结果
    # result_file =  evaluator.save_detection_results(sample_detections)

    # 使用COCO API进行评估
    print("COCO评估结果:")
    coco_eval = evaluator.evaluate_coco(result_file)

    # 计算自定义指标
    print("\n自定义指标:")
    custom_metrics = evaluator.calculate_custom_metrics(result_file)
    for cat_name, metrics in custom_metrics.items():
        print(f"{cat_name}: Precision={metrics['precision']:.3f}, "
              f"Recall={metrics['recall']:.3f}, F1={metrics['f1_score']:.3f}")
    
    # 生成可视化结果 
    evaluator.generate_detection_visualization(image_dir, result_file, max_images)

if __name__ == "__main__":
    main()