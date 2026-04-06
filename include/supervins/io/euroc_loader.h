#pragma once

#include "supervins/io/data_types.h"
#include "supervins/logging/logger.h"
#include <string>
#include <vector>
#include <fstream>
#include <sstream>

namespace supervins {

/**
 * @brief EUROC IMU数据加载器
 * 
 * 读取imu0/data.csv格式：
 * #timestamp [ns],w_x [rad s^-1],w_y,w_z,a_x [m s^-2],a_y,a_z
 * 1403636579763555584,-0.015625,0.03125,0.03125,0.118896,0.187744,9.871008
 */
class EurocImuLoader {
public:
    EurocImuLoader() = default;

    /**
     * @brief 加载EUROC IMU CSV文件
     * @param csv_path CSV文件路径
     * @return 是否成功加载
     */
    bool load(const std::string& csv_path) {
        std::ifstream file(csv_path);
        if (!file.is_open()) {
            SV_LOG_ERROR("Failed to open IMU CSV file: %s", csv_path.c_str());
            return false;
        }

        data_.clear();
        index_ = 0;

        std::string line;
        while (std::getline(file, line)) {
            // 跳过注释行和空行
            if (line.empty() || line[0] == '#') {
                continue;
            }

            std::stringstream ss(line);
            std::string token;
            std::vector<std::string> tokens;

            while (std::getline(ss, token, ',')) {
                tokens.push_back(token);
            }

            if (tokens.size() < 7) {
                continue;
            }

            try {
                ImuData imu;
                // 时间戳从纳秒转换为秒
                imu.timestamp = std::stoull(tokens[0]) / 1e9;
                // 角速度
                imu.angular_velocity.x() = std::stod(tokens[1]);
                imu.angular_velocity.y() = std::stod(tokens[2]);
                imu.angular_velocity.z() = std::stod(tokens[3]);
                // 加速度
                imu.linear_acceleration.x() = std::stod(tokens[4]);
                imu.linear_acceleration.y() = std::stod(tokens[5]);
                imu.linear_acceleration.z() = std::stod(tokens[6]);

                data_.push_back(imu);
            } catch (const std::exception& e) {
                SV_LOG_WARN("Failed to parse IMU line: %s", line.c_str());
                continue;
            }
        }

        file.close();
        SV_LOG_INFO("Loaded %zu IMU measurements from %s", data_.size(), csv_path.c_str());
        return true;
    }

    bool hasNext() const {
        return index_ < data_.size();
    }

    ImuData next() {
        if (!hasNext()) {
            SV_LOG_ERROR("IMU data exhausted");
            return ImuData();
        }
        return data_[index_++];
    }

    void reset() {
        index_ = 0;
    }

    size_t size() const {
        return data_.size();
    }

private:
    std::vector<ImuData> data_;
    size_t index_ = 0;
};

/**
 * @brief EUROC图像数据加载器
 * 
 * 读取cam0/data.csv格式：
 * #timestamp [ns],filename
 * 1403636579763555584,cam0/data/1403636579763555584.png
 */
class EurocImageLoader {
public:
    EurocImageLoader() = default;

    /**
     * @brief 加载EUROC图像数据
     * @param data_csv_path data.csv文件路径
     * @param image_dir 图像文件所在目录
     * @return 是否成功加载
     */
    bool load(const std::string& data_csv_path, const std::string& image_dir) {
        std::ifstream file(data_csv_path);
        if (!file.is_open()) {
            SV_LOG_ERROR("Failed to open image CSV file: %s", data_csv_path.c_str());
            return false;
        }

        image_dir_ = image_dir;
        // 确保目录路径以路径分隔符结尾
        if (!image_dir_.empty() && image_dir_.back() != '/' && image_dir_.back() != '\\') {
#ifdef _WIN32
            image_dir_ += '\\';
#else
            image_dir_ += '/';
#endif
        }

        timestamps_.clear();
        index_ = 0;

        std::string line;
        while (std::getline(file, line)) {
            // 跳过注释行和空行
            if (line.empty() || line[0] == '#') {
                continue;
            }

            std::stringstream ss(line);
            std::string token;
            std::vector<std::string> tokens;

            while (std::getline(ss, token, ',')) {
                tokens.push_back(token);
            }

            if (tokens.size() < 2) {
                continue;
            }

            try {
                double timestamp = std::stoull(tokens[0]) / 1e9;
                std::string filename = tokens[1];
                timestamps_.emplace_back(timestamp, filename);
            } catch (const std::exception& e) {
                SV_LOG_WARN("Failed to parse image line: %s", line.c_str());
                continue;
            }
        }

        file.close();
        SV_LOG_INFO("Loaded %zu image timestamps from %s", timestamps_.size(), data_csv_path.c_str());
        return true;
    }

    bool hasNext() const {
        return index_ < timestamps_.size();
    }

    ImageData next() {
        if (!hasNext()) {
            SV_LOG_ERROR("Image data exhausted");
            return ImageData();
        }

        auto& entry = timestamps_[index_++];
        double timestamp = entry.first;
        std::string filename = entry.second;

        // 构建完整路径
        std::string full_path = image_dir_ + filename;

        ImageData img_data;
        img_data.timestamp = timestamp;
        img_data.image = cv::imread(full_path, cv::IMREAD_GRAYSCALE);

        if (img_data.image.empty()) {
            SV_LOG_WARN("Failed to load image: %s", full_path.c_str());
            return img_data;
        }

        img_data.width = img_data.image.cols;
        img_data.height = img_data.image.rows;

        return img_data;
    }

    void reset() {
        index_ = 0;
    }

    size_t size() const {
        return timestamps_.size();
    }

private:
    std::string image_dir_;
    std::vector<std::pair<double, std::string>> timestamps_;
    size_t index_ = 0;
};

} // namespace supervins
