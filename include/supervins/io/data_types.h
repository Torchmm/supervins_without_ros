#pragma once

#include <Eigen/Dense>
#include <opencv2/core.hpp>
#include <string>
#include <vector>
#include <map>

namespace supervins {

/**
 * @brief IMU数据结构（替代sensor_msgs::Imu）
 */
struct ImuData {
    double timestamp = 0.0;
    Eigen::Vector3d linear_acceleration = Eigen::Vector3d::Zero();
    Eigen::Vector3d angular_velocity = Eigen::Vector3d::Zero();
};

/**
 * @brief 图像数据结构（替代sensor_msgs::Image）
 */
struct ImageData {
    double timestamp = 0.0;
    cv::Mat image;
    int width = 0;
    int height = 0;
};

/**
 * @brief 特征点数据结构（替代sensor_msgs::PointCloud）
 */
struct FeatureData {
    double timestamp = 0.0;
    // feature_id -> [(camera_id, [x, y, z, u, v, velocity_x, velocity_y])]
    std::map<int, std::vector<std::pair<int, Eigen::Matrix<double, 7, 1>>>> features;
};

/**
 * @brief 里程计数据结构（替代nav_msgs::Odometry）
 */
struct OdometryData {
    double timestamp = 0.0;
    Eigen::Vector3d position = Eigen::Vector3d::Zero();
    Eigen::Quaterniond orientation = Eigen::Quaterniond::Identity();
    Eigen::Vector3d velocity = Eigen::Vector3d::Zero();
};

/**
 * @brief 轨迹点数据结构
 */
struct TrajectoryPoint {
    double timestamp = 0.0;
    Eigen::Vector3d position = Eigen::Vector3d::Zero();
    Eigen::Quaterniond orientation = Eigen::Quaterniond::Identity();
    Eigen::Vector3d velocity = Eigen::Vector3d::Zero();
    Eigen::Vector3d ba = Eigen::Vector3d::Zero(); // accelerometer bias
    Eigen::Vector3d bg = Eigen::Vector3d::Zero(); // gyroscope bias
};

} // namespace supervins
