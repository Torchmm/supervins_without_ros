#pragma once

#include <string>
#include <Eigen/Dense>
#include <fstream>
#include <filesystem>

namespace supervins {

enum class OutputFormat {
    EUROC,  // timestamp,px,py,pz,qw,qx,qy,qz,vx,vy,vz
    TUM,    // timestamp tx ty tz qx qy qz qw
    KITTI   // 3x4 pose matrix rows
};

/**
 * @brief 轨迹输出写入器
 */
class TrajectoryWriter {
public:
    TrajectoryWriter() = default;
    ~TrajectoryWriter() { close(); }

    /**
     * @brief 打开输出文件
     * @param path 输出文件路径
     * @param format 输出格式
     */
    bool open(const std::string& path, OutputFormat format = OutputFormat::EUROC) {
        format_ = format;
        
        // 确保目录存在
        std::filesystem::path p(path);
        std::filesystem::create_directories(p.parent_path());
        
        file_.open(path, std::ios::out);
        if (!file_.is_open()) {
            return false;
        }
        
        path_ = path;
        return true;
    }

    /**
     * @brief 写入一个轨迹点
     * @param timestamp 时间戳（秒）
     * @param position 位置
     * @param orientation 姿态（四元数）
     * @param velocity 速度（可选，仅EUROC格式使用）
     */
    void write(double timestamp, 
               const Eigen::Vector3d& position,
               const Eigen::Quaterniond& orientation,
               const Eigen::Vector3d& velocity = Eigen::Vector3d::Zero()) {
        if (!file_.is_open()) {
            return;
        }

        switch (format_) {
            case OutputFormat::EUROC:
                writeEuroc(timestamp, position, orientation, velocity);
                break;
            case OutputFormat::TUM:
                writeTum(timestamp, position, orientation);
                break;
            case OutputFormat::KITTI:
                writeKitti(position, orientation);
                break;
        }
    }

    /**
     * @brief 关闭文件
     */
    void close() {
        if (file_.is_open()) {
            file_.close();
        }
    }

    /**
     * @brief 刷新缓冲区
     */
    void flush() {
        if (file_.is_open()) {
            file_.flush();
        }
    }

private:
    void writeEuroc(double timestamp, 
                    const Eigen::Vector3d& position,
                    const Eigen::Quaterniond& orientation,
                    const Eigen::Vector3d& velocity) {
        // EUROC格式: timestamp,px,py,pz,qw,qx,qy,qz,vx,vy,vz
        file_.precision(16);
        file_ << std::fixed << timestamp 
              << "," 
              << position.x() << "," << position.y() << "," << position.z() << ","
              << orientation.w() << "," << orientation.x() << "," << orientation.y() << "," << orientation.z() << ","
              << velocity.x() << "," << velocity.y() << "," << velocity.z()
              << std::endl;
    }

    void writeTum(double timestamp,
                  const Eigen::Vector3d& position,
                  const Eigen::Quaterniond& orientation) {
        // TUM格式: timestamp tx ty tz qx qy qz qw
        file_.precision(16);
        file_ << std::fixed << timestamp << " "
              << position.x() << " " << position.y() << " " << position.z() << " "
              << orientation.x() << " " << orientation.y() << " " << orientation.z() << " " << orientation.w()
              << std::endl;
    }

    void writeKitti(const Eigen::Vector3d& position,
                    const Eigen::Quaterniond& orientation) {
        // KITTI格式: 3x4变换矩阵（单行）
        Eigen::Matrix3d R = orientation.toRotationMatrix();
        file_.precision(16);
        file_ << std::fixed
              << R(0, 0) << " " << R(0, 1) << " " << R(0, 2) << " " << position.x() << " "
              << R(1, 0) << " " << R(1, 1) << " " << R(1, 2) << " " << position.y() << " "
              << R(2, 0) << " " << R(2, 1) << " " << R(2, 2) << " " << position.z()
              << std::endl;
    }

    std::string path_;
    std::ofstream file_;
    OutputFormat format_ = OutputFormat::EUROC;
};

} // namespace supervins
