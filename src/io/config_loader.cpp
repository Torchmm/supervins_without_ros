#include "supervins/io/config_loader.h"
#include <opencv2/core/persistence.hpp>
#include <opencv2/core/eigen.hpp>

#ifndef _WIN32
#include <filesystem>
#else
#define NOMINMAX
#include <filesystem>
#endif

namespace supervins {

std::string getConfigDirectory(const std::string& config_file) {
    std::filesystem::path p(config_file);
    return p.parent_path().string();
}

std::string resolvePath(const std::string& base_path, const std::string& path) {
    std::filesystem::path p(path);
    if (p.is_absolute()) {
        return path;
    }
    // 相对路径，基于base_path解析
    return (std::filesystem::path(base_path) / p).string();
}

Config loadConfig(const std::string& config_file) {
    Config config;
    
    // 检查文件是否存在
    if (!std::filesystem::exists(config_file)) {
        SV_LOG_FATAL("Config file does not exist: %s", config_file.c_str());
    }
    
    config.base_path = getConfigDirectory(config_file);
    SV_LOG_INFO("Loading config from: %s", config_file.c_str());
    SV_LOG_INFO("Base path: %s", config.base_path.c_str());
    
    cv::FileStorage fs(config_file, cv::FileStorage::READ);
    if (!fs.isOpened()) {
        SV_LOG_FATAL("Failed to open config file: %s", config_file.c_str());
    }
    
    // 通用参数
    if (fs["imu"].isNone()) {
        SV_LOG_WARN("imu not specified, defaulting to 1");
    } else {
        fs["imu"] >> config.use_imu;
    }
    
    if (fs["num_of_cam"].isNone()) {
        SV_LOG_WARN("num_of_cam not specified, defaulting to 1");
    } else {
        fs["num_of_cam"] >> config.num_of_cam;
    }
    
    if (fs["image_width"].isNone()) {
        SV_LOG_WARN("image_width not specified, defaulting to 752");
    } else {
        fs["image_width"] >> config.image_width;
    }
    
    if (fs["image_height"].isNone()) {
        SV_LOG_WARN("image_height not specified, defaulting to 480");
    } else {
        fs["image_height"] >> config.image_height;
    }
    
    // 外参估计
    if (!fs["estimate_extrinsic"].isNone()) {
        fs["estimate_extrinsic"] >> config.estimate_extrinsic;
    }
    
    // 读取相机外参
    config.body_T_cam.resize(config.num_of_cam);
    config.ric.resize(config.num_of_cam);
    config.tic.resize(config.num_of_cam);
    
    for (int i = 0; i < config.num_of_cam; ++i) {
        std::string key = "body_T_cam" + std::to_string(i);
        if (!fs[key].isNone()) {
            cv::Mat mat;
            fs[key] >> mat;
            cv::cv2eigen(mat, config.body_T_cam[i]);
            config.ric[i] = config.body_T_cam[i].block<3, 3>(0, 0);
            config.tic[i] = config.body_T_cam[i].block<3, 1>(0, 3);
            SV_LOG_INFO("Loaded extrinsic for cam%d", i);
        } else {
            SV_LOG_WARN("Extrinsic %s not found, using identity", key.c_str());
            config.ric[i] = Eigen::Matrix3d::Identity();
            config.tic[i] = Eigen::Vector3d::Zero();
        }
    }
    
    // 多线程
    if (!fs["multiple_thread"].isNone()) {
        fs["multiple_thread"] >> config.multiple_thread;
    }
    
    // 特征跟踪参数
    if (!fs["max_cnt"].isNone()) fs["max_cnt"] >> config.max_cnt;
    if (!fs["min_dist"].isNone()) fs["min_dist"] >> config.min_dist;
    if (!fs["F_threshold"].isNone()) fs["F_threshold"] >> config.f_threshold;
    if (!fs["show_track"].isNone()) fs["show_track"] >> config.show_track;
    if (!fs["flow_back"].isNone()) fs["flow_back"] >> config.flow_back;
    if (!fs["matche_score_threshold"].isNone()) fs["matche_score_threshold"] >> config.match_score_threshold;
    if (!fs["ransacReprojThreshold"].isNone()) fs["ransacReprojThreshold"] >> config.ransac_reproj_threshold;
    
    // 优化参数
    if (!fs["max_solver_time"].isNone()) fs["max_solver_time"] >> config.max_solver_time;
    if (!fs["max_num_iterations"].isNone()) fs["max_num_iterations"] >> config.max_num_iterations;
    if (!fs["keyframe_parallax"].isNone()) fs["keyframe_parallax"] >> config.keyframe_parallax;
    
    // IMU参数
    if (!fs["acc_n"].isNone()) fs["acc_n"] >> config.acc_n;
    if (!fs["gyr_n"].isNone()) fs["gyr_n"] >> config.gyr_n;
    if (!fs["acc_w"].isNone()) fs["acc_w"] >> config.acc_w;
    if (!fs["gyr_w"].isNone()) fs["gyr_w"] >> config.gyr_w;
    if (!fs["g_norm"].isNone()) fs["g_norm"] >> config.g_norm;
    
    // 时间同步参数
    if (!fs["estimate_td"].isNone()) fs["estimate_td"] >> config.estimate_td;
    if (!fs["td"].isNone()) fs["td"] >> config.td;
    
    // 输出路径
    if (!fs["output_path"].isNone()) {
        std::string output_path_rel;
        fs["output_path"] >> output_path_rel;
        config.output_path = resolvePath(config.base_path, output_path_rel);
    } else {
        config.output_path = resolvePath(config.base_path, "output");
    }
    
    // 回环检测参数
    if (!fs["load_previous_pose_graph"].isNone()) {
        fs["load_previous_pose_graph"] >> config.load_previous_pose_graph;
    }
    if (!fs["pose_graph_save_path"].isNone()) {
        std::string pose_graph_path_rel;
        fs["pose_graph_save_path"] >> pose_graph_path_rel;
        config.pose_graph_save_path = resolvePath(config.base_path, pose_graph_path_rel);
    }
    if (!fs["save_image"].isNone()) fs["save_image"] >> config.save_image;
    
    // 深度学习特征权重路径
    if (!fs["extractor_weight_path"].isNone()) {
        std::string extractor_path_rel;
        fs["extractor_weight_path"] >> extractor_path_rel;
        config.extractor_weight_path = resolvePath(config.base_path, extractor_path_rel);
    }
    if (!fs["matcher_weight_path"].isNone()) {
        std::string matcher_path_rel;
        fs["matcher_weight_path"] >> matcher_path_rel;
        config.matcher_weight_path = resolvePath(config.base_path, matcher_path_rel);
    }
    if (!fs["voc_relative_path"].isNone()) {
        std::string voc_path_rel;
        fs["voc_relative_path"] >> voc_path_rel;
        config.voc_path = resolvePath(config.base_path, voc_path_rel);
    }
    
    // 相机标定文件路径
    if (!fs["cam0_calib"].isNone()) {
        std::string cam0_calib_rel;
        fs["cam0_calib"] >> cam0_calib_rel;
        config.cam_calib_paths.push_back(resolvePath(config.base_path, cam0_calib_rel));
    }
    if (!fs["cam1_calib"].isNone()) {
        std::string cam1_calib_rel;
        fs["cam1_calib"] >> cam1_calib_rel;
        config.cam_calib_paths.push_back(resolvePath(config.base_path, cam1_calib_rel));
    }
    
    fs.release();
    
    // 打印加载的配置
    SV_LOG_INFO("Configuration loaded successfully:");
    SV_LOG_INFO("  use_imu: %d", config.use_imu);
    SV_LOG_INFO("  num_of_cam: %d", config.num_of_cam);
    SV_LOG_INFO("  image_size: %dx%d", config.image_width, config.image_height);
    SV_LOG_INFO("  max_cnt: %d", config.max_cnt);
    SV_LOG_INFO("  acc_n: %.4f, gyr_n: %.4f", config.acc_n, config.gyr_n);
    SV_LOG_INFO("  output_path: %s", config.output_path.c_str());
    
    return config;
}

} // namespace supervins
