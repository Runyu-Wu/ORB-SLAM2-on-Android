/*
 * 2D栅格地图生成与查看器
 * 
 * 版权所有 (C) 2025 吴润裕、邢家伟
 * 杭州电子科技大学
 * 
 * 功能说明：
 * - 将SLAM生成的3D点云投影转换为2D占据栅格地图
 * - 支持地图实时更新和可视化显示
 * - 实现地图保存和导出功能
 * - 适用于移动机器人导航和路径规划应用
 * - 集成高度过滤和障碍物检测算法
 * 
 * 创建日期：2025年
 * 作者：吴润裕、邢家伟
 */
package com.example.ys.orbtest;

import android.graphics.Bitmap;
import android.os.Bundle;
import android.os.Environment;
import android.util.Log;
import android.view.View;
import android.widget.Button;
import android.widget.ImageView;
import android.widget.TextView;
import android.widget.Toast;
import androidx.appcompat.app.AppCompatActivity;
import java.io.File;
import java.io.FileOutputStream;

/**
 * 2D栅格地图查看器
 * 从ORB-SLAM2的3D点云生成2D占据栅格地图
 */
public class GridMapViewerActivity extends AppCompatActivity {
    private static final String TAG = "GridMapViewer";
    
    private ImageView mapImageView;
    private TextView infoTextView;
    private Button generateButton;
    private Button saveButton;
    
    static {
        System.loadLibrary("native-lib");
    }
    
    // Native方法声明
    private native void nativeInitGridMap(float resolution, float minHeight, float maxHeight,
                                         int mapWidth, int mapHeight, 
                                         float originX, float originZ);
    private native byte[] nativeGenerateGridMap();
    private native byte[] nativeGetGridMapVisualization();
    private native int[] nativeGetGridMapSize();
    private native boolean nativeSaveGridMap(String filepath);
    
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_grid_map_viewer);
        
        // 初始化UI
        mapImageView = findViewById(R.id.mapImageView);
        infoTextView = findViewById(R.id.infoTextView);
        generateButton = findViewById(R.id.generateButton);
        saveButton = findViewById(R.id.saveButton);
        
        // 初始化地图生成器
        initGridMapGenerator();
        
        // 生成地图按钮
        generateButton.setOnClickListener(v -> generateGridMap());
        
        // 保存地图按钮
        saveButton.setOnClickListener(v -> saveGridMap());
        saveButton.setEnabled(false);
        
        updateInfo("点击'生成地图'按钮来创建2D栅格地图");
    }
    
    /**
     * 初始化地图生成器参数
     */
    private void initGridMapGenerator() {
        float resolution = 0.05f;    // 5cm分辨率
        float minHeight = -0.5f;     // 地面以下50cm
        float maxHeight = 2.0f;      // 地面以上2m
        int mapWidth = 400;          // 20m x 20m 地图
        int mapHeight = 400;
        float originX = -10.0f;      // 中心在原点
        float originZ = -10.0f;
        
        nativeInitGridMap(resolution, minHeight, maxHeight, mapWidth, mapHeight, originX, originZ);
        Log.i(TAG, "Grid map generator initialized");
    }
    
    /**
     * 生成2D栅格地图
     */
    private void generateGridMap() {
        updateInfo("正在生成2D栅格地图...");
        
        new Thread(() -> {
            try {
                // 生成地图
                byte[] mapData = nativeGenerateGridMap();
                if (mapData == null) {
                    runOnUiThread(() -> {
                        updateInfo("地图生成失败：没有可用的点云数据");
                        Toast.makeText(this, "请先进行SLAM建图", Toast.LENGTH_SHORT).show();
                    });
                    return;
                }
                
                // 获取可视化图像
                byte[] visualData = nativeGetGridMapVisualization();
                int[] size = nativeGetGridMapSize();
                
                if (visualData != null && size != null && size.length == 2) {
                    int width = size[0];
                    int height = size[1];
                    
                    // 创建Bitmap
                    Bitmap bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
                    
                    // 填充像素数据 (RGB)
                    int[] pixels = new int[width * height];
                    for (int i = 0; i < width * height; i++) {
                        int r = visualData[i * 3] & 0xFF;
                        int g = visualData[i * 3 + 1] & 0xFF;
                        int b = visualData[i * 3 + 2] & 0xFF;
                        pixels[i] = 0xFF000000 | (r << 16) | (g << 8) | b;
                    }
                    bitmap.setPixels(pixels, 0, width, 0, 0, width, height);
                    
                    // 更新UI
                    runOnUiThread(() -> {
                        mapImageView.setImageBitmap(bitmap);
                        updateInfo(String.format("地图尺寸: %d x %d\n分辨率: 5cm/格子\n" +
                                               "黑色=障碍物, 白色=空闲, 灰色=未知", 
                                               width, height));
                        saveButton.setEnabled(true);
                        Toast.makeText(this, "地图生成成功！", Toast.LENGTH_SHORT).show();
                    });
                } else {
                    runOnUiThread(() -> {
                        updateInfo("地图生成失败：无法获取可视化数据");
                    });
                }
                
            } catch (Exception e) {
                Log.e(TAG, "Error generating grid map", e);
                runOnUiThread(() -> {
                    updateInfo("地图生成出错：" + e.getMessage());
                    Toast.makeText(this, "生成失败", Toast.LENGTH_SHORT).show();
                });
            }
        }).start();
    }
    
    /**
     * 保存地图到文件
     */
    private void saveGridMap() {
        File dir = new File(Environment.getExternalStoragePublicDirectory(
                Environment.DIRECTORY_PICTURES), "ORB_SLAM2_Maps");
        if (!dir.exists()) {
            dir.mkdirs();
        }
        
        String filename = "grid_map_" + System.currentTimeMillis() + ".png";
        File file = new File(dir, filename);
        
        if (nativeSaveGridMap(file.getAbsolutePath())) {
            Toast.makeText(this, "地图已保存到: " + file.getAbsolutePath(), 
                         Toast.LENGTH_LONG).show();
            Log.i(TAG, "Map saved to: " + file.getAbsolutePath());
        } else {
            Toast.makeText(this, "保存失败", Toast.LENGTH_SHORT).show();
        }
    }
    
    /**
     * 更新信息文本
     */
    private void updateInfo(String info) {
        infoTextView.setText(info);
    }
}
