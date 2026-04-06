#pragma once

#include <string>
#include <vector>
#include <Eigen/Dense>
#include <opencv2/core.hpp>
#include "supervins/logging/logger.h"

namespace supervins {

/**
 * @brief 配置结构体
 */
struct Config {
    // 通用参数
    int use_imu = 1;
    int num_of_cam = 1;
    int image_width = 752;
    int image_height = 480;
    
    // 外参估计
    int estimate_extrinsic = 1;
    std::vector<Eigen::Matrix4d> body_T_cam; // 相机到IMU的变换矩阵
    std::vector<Eigen::Matrix3d> ric; // 旋转矩阵
    std::vector<Eigen::Vector3d> tic; // 平移向量
    
    // 多线程
    int multiple_thread = 1;
    
    // 特征跟踪参数
    int max_cnt = 150;
    int min_dist = 10;
    double f_threshold = 1.0;
    int show_track = 1;
    int flow_back = 1;
    double match_score_threshold = 0.7;
    double ransac_reproj_threshold = 0.5;
    
    // 优化参数
    double max_solver_time = 0.04;
    int max_num_iterations = 8;
    double keyframe_parallax = 10.0;
    
    // IMU参数
    double acc_n = 0.1;
    double gyr_n = 0.01;
    double acc_w = 0.001;
    double gyr_w = 0.0001;
    double g_norm = 9.81007;
    
    // 时间同步参数
    int estimate_td = 0;
    double td = 0.0;
    
    // 输出路径
    std::string output_path;
    
    // 回环检测参数（保留但暂不使用）
    int load_previous_pose_graph = 0;
    std::string pose_graph_save_path;
    int save_image = 1;
    
    // 深度学习特征权重路径
    std::string extractor_weight_path;
    std::string matcher_weight_path;
    std::string voc_path;
    
    // 相机标定文件路径
    std::vector<std::string> cam_calib_paths;
    
    // 基础路径（配置文件所在目录）
    std::string base_path;
};

/**
 * @brief 加载配置文件
 * @param config_file YAML配置文件路径
 * @return Config 配置结构体
 */
Config loadConfig(const std::string& config_file);

/**
 * @brief 获取配置文件所在目录
 */
std::string getConfigDirectory(const std::string& config_file);

/**
 * @brief 解析路径（处理相对路径）
 */
std::string resolvePath(const std::string& base_path, const std::string& path);

} // namespace supervins
