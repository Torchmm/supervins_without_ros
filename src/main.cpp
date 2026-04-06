/*******************************************************
 * SuperVINS - Cross-platform Visual-Inertial Odometry
 * 
 * Refactored from ROS-dependent version to standalone C++ application
 * Supports Windows and Ubuntu
 * 
 * Usage:
 *   supervins <config_file> <data_directory>
 *   
 * Example:
 *   supervins config/euroc/euroc_mono_imu_config.yaml /path/to/EUROC/mav0
 *******************************************************/

#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <mutex>
#include <queue>
#include <chrono>
#include <filesystem>

#include <Eigen/Dense>
#include <opencv2/opencv.hpp>

#include "supervins/logging/logger.h"
#include "supervins/io/data_types.h"
#include "supervins/io/euroc_loader.h"
#include "supervins/io/config_loader.h"
#include "supervins/io/output_writer.h"

#include "estimator/estimator.h"
#include "estimator/parameters.h"

// 全局变量
Estimator estimator;
std::atomic<bool> g_running{true};

// 数据队列和同步锁
std::queue<supervins::ImuData> imu_queue;
std::mutex imu_mutex;

/**
 * @brief IMU数据读取线程
 */
void imu_reader_thread(supervins::EurocImuLoader& imu_loader)
{
    SV_LOG_INFO("IMU reader thread started");
    
    while (g_running && imu_loader.hasNext())
    {
        supervins::ImuData imu = imu_loader.next();
        
        imu_mutex.lock();
        imu_queue.push(imu);
        imu_mutex.unlock();
        
        // 直接输入到估计器
        estimator.inputIMU(imu.timestamp, imu.linear_acceleration, imu.angular_velocity);
    }
    
    SV_LOG_INFO("IMU reader thread finished");
}

/**
 * @brief 图像数据处理线程
 */
void image_processor_thread(supervins::EurocImageLoader& img_loader, bool stereo, supervins::EurocImageLoader* img1_loader)
{
    SV_LOG_INFO("Image processor thread started");
    
    while (g_running && img_loader.hasNext())
    {
        supervins::ImageData img0 = img_loader.next();
        
        if (img0.image.empty())
        {
            SV_LOG_WARN("Empty image at timestamp %f, skipping", img0.timestamp);
            continue;
        }
        
        if (stereo && img1_loader && img1_loader->hasNext())
        {
            // 双目模式：同步左右目图像
            supervins::ImageData img1 = img1_loader->next();
            
            if (!img1.image.empty())
            {
                // 时间戳同步检查（3ms容差）
                double time_diff = std::abs(img0.timestamp - img1.timestamp);
                if (time_diff < 0.003)
                {
                    estimator.inputImage(img0.timestamp, img0.image, img1.image);
                }
                else
                {
                    SV_LOG_WARN("Stereo image timestamp mismatch: %f > 3ms", time_diff);
                }
            }
        }
        else
        {
            // 单目模式
            estimator.inputImage(img0.timestamp, img0.image);
        }
        
        // 控制处理速度，避免过快
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    
    SV_LOG_INFO("Image processor thread finished");
}

/**
 * @brief 打印使用说明
 */
void print_usage(const char* program_name)
{
    std::cout << "SuperVINS - Cross-platform Visual-Inertial Odometry" << std::endl;
    std::cout << "Usage: " << program_name << " <config_file> <data_directory>" << std::endl;
    std::cout << std::endl;
    std::cout << "Arguments:" << std::endl;
    std::cout << "  config_file     Path to YAML configuration file" << std::endl;
    std::cout << "  data_directory  Path to EUROC dataset directory (containing mav0/)" << std::endl;
    std::cout << std::endl;
    std::cout << "Example:" << std::endl;
    std::cout << "  " << program_name << " config/euroc/euroc_mono_imu_config.yaml /data/EUROC/V2_01_easy/mav0" << std::endl;
}

int main(int argc, char** argv)
{
    // 设置日志级别
    supervins::Logger::instance().set_min_level(supervins::LogLevel::SV_DEBUG);
    
    SV_LOG_INFO("========================================");
    SV_LOG_INFO("SuperVINS Cross-Platform VIO System");
    SV_LOG_INFO("========================================");
    
    // 1. 检查命令行参数
    if (argc < 3)
    {
        print_usage(argv[0]);
        return 1;
    }
    
    std::string config_file = argv[1];
    std::string data_dir = argv[2];
    
    SV_LOG_INFO("Config file: %s", config_file.c_str());
    SV_LOG_INFO("Data directory: %s", data_dir.c_str());
    
    // 2. 加载配置
    supervins::Config config = supervins::loadConfig(config_file);
    
    // 设置全局参数（兼容原有代码）
    readParameters(config_file);
    
    // 设置权重路径
    std::string config_dir = supervins::getConfigDirectory(config_file);
    extractor_weight_global_path = config_dir + "/" + extractor_weight_relative_path;
    matcher_weight_global_path = config_dir + "/" + matcher_weight_relative_path;
    
    // 确保输出目录存在
    if (!std::filesystem::exists(OUTPUT_FOLDER))
    {
        std::filesystem::create_directories(OUTPUT_FOLDER);
    }
    
    // 创建输出文件
    std::ofstream fout(VINS_RESULT_PATH, std::ios::out);
    fout << "#timestamp,px,py,pz,qw,qx,qy,qz,vx,vy,vz" << std::endl;
    fout.close();
    
    // 3. 初始化估计器
    SV_LOG_INFO("Initializing estimator...");
    estimator.setParameter();
    SV_LOG_INFO("Estimator initialized");
    
    // 4. 加载EUROC数据
    SV_LOG_INFO("Loading EUROC data...");
    
    // 构建数据路径
    std::string cam0_data_csv = data_dir + "/cam0/data.csv";
    std::string cam0_image_dir = data_dir + "/cam0/data";
    std::string imu_data_csv = data_dir + "/imu0/data.csv";
    
    // 初始化图像加载器
    supervins::EurocImageLoader img0_loader;
    if (!img0_loader.load(cam0_data_csv, cam0_image_dir))
    {
        SV_LOG_FATAL("Failed to load cam0 images");
        return 1;
    }
    
    // 双目模式下加载右目图像
    bool stereo = (STEREO == 1);
    supervins::EurocImageLoader img1_loader;
    if (stereo)
    {
        std::string cam1_data_csv = data_dir + "/cam1/data.csv";
        std::string cam1_image_dir = data_dir + "/cam1/data";
        if (!img1_loader.load(cam1_data_csv, cam1_image_dir))
        {
            SV_LOG_FATAL("Failed to load cam1 images");
            return 1;
        }
    }
    
    // 初始化IMU加载器
    supervins::EurocImuLoader imu_loader;
    if (USE_IMU)
    {
        if (!imu_loader.load(imu_data_csv))
        {
            SV_LOG_FATAL("Failed to load IMU data");
            return 1;
        }
    }
    
    SV_LOG_INFO("Data loaded: %zu images, %zu IMU measurements", 
                img0_loader.size(), imu_loader.size());
    
    // 5. 启动处理线程
    SV_LOG_INFO("Starting processing threads...");
    
    std::thread* imu_thread = nullptr;
    std::thread* image_thread = nullptr;
    
    // 启动IMU线程
    if (USE_IMU)
    {
        imu_thread = new std::thread(imu_reader_thread, std::ref(imu_loader));
    }
    
    // 启动图像处理线程
    if (stereo)
    {
        image_thread = new std::thread(image_processor_thread, 
                                       std::ref(img0_loader), 
                                       true, 
                                       &img1_loader);
    }
    else
    {
        image_thread = new std::thread(image_processor_thread, 
                                       std::ref(img0_loader), 
                                       false, 
                                       nullptr);
    }
    
    // 6. 等待处理完成
    SV_LOG_INFO("Processing data...");
    
    if (image_thread)
    {
        image_thread->join();
        delete image_thread;
    }
    
    if (imu_thread)
    {
        imu_thread->join();
        delete imu_thread;
    }
    
    // 7. 等待估计器完成所有处理
    SV_LOG_INFO("Waiting for estimator to finish...");
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 8. 输出统计信息
    SV_LOG_INFO("========================================");
    SV_LOG_INFO("Processing Complete!");
    SV_LOG_INFO("========================================");
    SV_LOG_INFO("Results saved to: %s", VINS_RESULT_PATH.c_str());
    SV_LOG_INFO("Total images processed: %zu", img0_loader.size());
    if (USE_IMU)
    {
        SV_LOG_INFO("Total IMU measurements: %zu", imu_loader.size());
    }
    
    return 0;
}
