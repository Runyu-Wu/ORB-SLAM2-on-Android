package com.example.ys.orbtest;

import android.app.Activity;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.view.MotionEvent;
import android.view.ScaleGestureDetector;
import android.view.View;
import android.widget.Button;
import android.view.Window;
import android.view.WindowManager;

import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public class PangolinViewerActivity extends Activity {
    
    private GLSurfaceView mGLSurfaceView;
    private PangolinRenderer mRenderer;
    private ScaleGestureDetector mScaleDetector;
    private float mLastTouchX, mLastTouchY;
    
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        
        // Remove title bar and make fullscreen
        requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                           WindowManager.LayoutParams.FLAG_FULLSCREEN);
        
        // Set content view to use our new layout
        setContentView(R.layout.activity_pangolin_viewer);
        
        // Get the GLSurfaceView from layout
        mGLSurfaceView = findViewById(R.id.glSurfaceView);
        mGLSurfaceView.setEGLContextClientVersion(2); // Use OpenGL ES 2.0
        
        mRenderer = new PangolinRenderer();
        mGLSurfaceView.setRenderer(mRenderer);
        
        // 设置为连续渲染模式，确保实时更新SLAM点云
        mGLSurfaceView.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
        
        android.util.Log.i("PangolinViewer", "GLSurfaceView set to CONTINUOUS rendering mode for real-time updates");
        
        // 设置触摸控制
        setupTouchControls();
        
        // 设置按键控制
        setupButtonControls();
        
        // 获取传递的SLAM系统指针
        long slamPtr = getIntent().getLongExtra("slam_ptr", 0);
        if (slamPtr != 0) {
            nativeSetSLAMSystem(slamPtr);
            android.util.Log.i("PangolinViewer", "SLAM system pointer set: " + slamPtr);
        } else {
            android.util.Log.e("PangolinViewer", "No SLAM system pointer received!");
        }
    }
    
    @Override
    protected void onResume() {
        super.onResume();
        mGLSurfaceView.onResume();
    }
    
    @Override
    protected void onPause() {
        super.onPause();
        mGLSurfaceView.onPause();
    }
    
    private void setupTouchControls() {
        // 初始化缩放手势检测器
        mScaleDetector = new ScaleGestureDetector(this, new ScaleGestureDetector.SimpleOnScaleGestureListener() {
            @Override
            public boolean onScale(ScaleGestureDetector detector) {
                float scaleFactor = detector.getScaleFactor();
                android.util.Log.d("PangolinViewer", "Scale factor: " + scaleFactor);
                nativeOnScale(scaleFactor);
                
                // 强制请求重绘以确保实时更新
                mGLSurfaceView.requestRender();
                
                return true;
            }
        });
        
        // 设置GLSurfaceView为可点击和可聚焦
        mGLSurfaceView.setClickable(true);
        mGLSurfaceView.setFocusable(true);
        mGLSurfaceView.setFocusableInTouchMode(true);
        
        // 设置触摸监听器
        mGLSurfaceView.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View v, MotionEvent event) {
                // 首先处理缩放手势
                boolean scaledHandled = mScaleDetector.onTouchEvent(event);
                
                // 如果不是缩放手势，处理拖拽手势
                if (!mScaleDetector.isInProgress()) {
                    switch (event.getAction()) {
                        case MotionEvent.ACTION_DOWN:
                            mLastTouchX = event.getX();
                            mLastTouchY = event.getY();
                            break;
                        
                        case MotionEvent.ACTION_MOVE:
                            if (!mScaleDetector.isInProgress()) {
                                float deltaX = event.getX() - mLastTouchX;
                                float deltaY = event.getY() - mLastTouchY;
                                
                                // 添加调试信息
                                android.util.Log.d("PangolinViewer", "Touch move: deltaX=" + deltaX + ", deltaY=" + deltaY);
                                
                                nativeOnTouch(deltaX, deltaY);
                                
                                // 强制请求重绘以确保实时更新
                                mGLSurfaceView.requestRender();
                                
                                mLastTouchX = event.getX();
                                mLastTouchY = event.getY();
                            }
                            break;
                            
                        case MotionEvent.ACTION_POINTER_DOWN:
                            // 双指触摸开始，记录当前位置
                            if (event.getPointerCount() == 2) {
                                mLastTouchX = event.getX();
                                mLastTouchY = event.getY();
                            }
                            break;
                    }
                }
                return true;
            }
        });
        
        // 添加双击重置视图功能
        mGLSurfaceView.setOnClickListener(new View.OnClickListener() {
            private long lastClickTime = 0;
            
            @Override
            public void onClick(View v) {
                long currentTime = System.currentTimeMillis();
                if (currentTime - lastClickTime < 300) {
                    // 双击重置视图
                    nativeResetView();
                    android.util.Log.i("PangolinViewer", "View reset by double tap");
                }
                lastClickTime = currentTime;
            }
        });
    }
    
    private void setupButtonControls() {
        // X轴旋转控制
        Button btnXMinus = findViewById(R.id.btnXMinus);
        Button btnXPlus = findViewById(R.id.btnXPlus);
        
        btnXMinus.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeRotateX(-5.0f);
                android.util.Log.d("PangolinViewer", "X axis rotate -");
            }
        });
        
        btnXPlus.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeRotateX(5.0f);
                android.util.Log.d("PangolinViewer", "X axis rotate +");
            }
        });
        
        // Y轴旋转控制
        Button btnYMinus = findViewById(R.id.btnYMinus);
        Button btnYPlus = findViewById(R.id.btnYPlus);
        
        btnYMinus.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeRotateY(-5.0f);
                android.util.Log.d("PangolinViewer", "Y axis rotate -");
            }
        });
        
        btnYPlus.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeRotateY(5.0f);
                android.util.Log.d("PangolinViewer", "Y axis rotate +");
            }
        });
        
        // Z轴缩放控制
        Button btnZMinus = findViewById(R.id.btnZMinus);
        Button btnZPlus = findViewById(R.id.btnZPlus);
        
        btnZMinus.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeZoom(2.0f);  // 增大缩放量，正值表示远离
                android.util.Log.d("PangolinViewer", "Zoom out");
            }
        });
        
        btnZPlus.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeZoom(-2.0f);  // 增大缩放量，负值表示靠近
                android.util.Log.d("PangolinViewer", "Zoom in");
            }
        });
        
        // 重置视图
        Button btnReset = findViewById(R.id.btnReset);
        btnReset.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeResetView();
                android.util.Log.d("PangolinViewer", "View reset");
            }
        });

        // 自动居中切换按钮
        Button btnAutoCenter = findViewById(R.id.btnAutoCenter);
        btnAutoCenter.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                nativeToggleAutoCenter();
                android.util.Log.d("PangolinViewer", "Auto-center toggled");
            }
        });

        // 尺度校正按钮
        Button btnScaleCalibration = findViewById(R.id.btnScaleCalibration);
        btnScaleCalibration.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                android.util.Log.d("PangolinViewer", "Scale calibration requested");
                showScaleCalibrationDialog();
            }
        });

        // 生成2D地图按钮
        Button btnGenerate2DMap = findViewById(R.id.btnGenerate2DMap);
        btnGenerate2DMap.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                android.util.Log.d("PangolinViewer", "Generating 2D grid map...");
                new Thread(new Runnable() {
                    @Override
                    public void run() {
                        try {
                            // 首先计算点云边界
                            float[] bounds = nativeCalculateMapBounds();
                            if (bounds == null || bounds.length != 4) {
                                runOnUiThread(new Runnable() {
                                    @Override
                                    public void run() {
                                        android.widget.Toast.makeText(PangolinViewerActivity.this,
                                            "无法计算地图边界：点云数据不足", android.widget.Toast.LENGTH_SHORT).show();
                                    }
                                });
                                return;
                            }
                            
                            float minX = bounds[0], maxX = bounds[1];
                            float minZ = bounds[2], maxZ = bounds[3];
                            
                            android.util.Log.d("PangolinViewer", String.format(
                                "Point cloud bounds: X=[%.2f, %.2f], Z=[%.2f, %.2f]",
                                minX, maxX, minZ, maxZ));
                            
                            // 🚨 检测SLAM追踪失败
                            float rangeX = maxX - minX;
                            float rangeZ = maxZ - minZ;
                            if (rangeX < 0.5f && rangeZ < 0.5f) {
                                android.util.Log.e("PangolinViewer", "========================================");
                                android.util.Log.e("PangolinViewer", "⚠️  SLAM TRACKING FAILURE DETECTED!");
                                android.util.Log.e("PangolinViewer", "Point cloud range: " + 
                                    String.format("%.2fm x %.2fm", rangeX, rangeZ) + " (TOO SMALL!)");
                                android.util.Log.e("PangolinViewer", "========================================");
                                
                                runOnUiThread(new Runnable() {
                                    @Override
                                    public void run() {
                                        android.app.AlertDialog.Builder builder = new android.app.AlertDialog.Builder(PangolinViewerActivity.this);
                                        builder.setTitle("⚠️ SLAM追踪失败");
                                        builder.setMessage(
                                            "检测到点云范围极小 (" + String.format("%.2fm x %.2fm", rangeX, rangeZ) + ")\n\n" +
                                            "这表明SLAM系统未能正确追踪相机运动。\n\n" +
                                            "🔧 解决方案:\n\n" +
                                            "1️⃣ 重启APP并重新初始化\n\n" +
                                            "2️⃣ 初始化时:\n" +
                                            "   • 保持手机完全静止3-5秒\n" +
                                            "   • 对准纹理丰富的表面\n" +
                                            "     (书架/海报/键盘)\n" +
                                            "   • 等待特征点稳定显示\n\n" +
                                            "3️⃣ 移动时:\n" +
                                            "   • 极慢速移动(<5cm/秒)\n" +
                                            "   • 每移动一小步停顿1秒\n" +
                                            "   • 保持70%画面重叠"
                                        );
                                        builder.setPositiveButton("我知道了", null);
                                        builder.setNegativeButton("查看日志", new android.content.DialogInterface.OnClickListener() {
                                            @Override
                                            public void onClick(android.content.DialogInterface dialog, int which) {
                                                // 用户可以查看logcat了解详情
                                            }
                                        });
                                        builder.show();
                                    }
                                });
                                return; // 停止生成地图
                            }
                            
                            // 添加边界扩展（每侧增加2米留白）
                            float margin = 2.0f;
                            minX -= margin;
                            maxX += margin;
                            minZ -= margin;
                            maxZ += margin;
                            
                            // 计算地图范围
                            float mapRangeX = maxX - minX;
                            float mapRangeZ = maxZ - minZ;
                            float maxRange = Math.max(mapRangeX, mapRangeZ);
                            
                            // 使地图为正方形（以最大范围为准）
                            float centerX = (minX + maxX) / 2.0f;
                            float centerZ = (minZ + maxZ) / 2.0f;
                            float halfRange = maxRange / 2.0f;
                            
                            float originX = centerX - halfRange;
                            float originZ = centerZ - halfRange;
                            
                            // 分辨率和地图尺寸
                            float resolution = 0.05f; // 5cm分辨率
                            int mapSize = (int)(maxRange / resolution);
                            
                            // 限制地图尺寸（避免过大）
                            if (mapSize > 800) {
                                mapSize = 800;
                                resolution = maxRange / 800.0f;
                                android.util.Log.w("PangolinViewer", 
                                    String.format("Map size limited to 800x800, resolution adjusted to %.3fm", resolution));
                            }
                            
                            // 诊断模式：使用极宽的高度范围，不过滤任何点
                            float groundHeight = nativeEstimateGroundHeight();
                            float minHeight = -20.0f;  // 诊断：-20米（原来是 groundHeight + 0.0f）
                            float maxHeight = 20.0f;   // 诊断：+20米（原来是 groundHeight + 0.8f）
                            
                            android.util.Log.w("PangolinViewer", "DIAGNOSTIC MODE: Using wide height range [-20m, +20m] to see all points");
                            
                            android.util.Log.d("PangolinViewer", String.format(
                                "Ground height: %.2fm, Height range: [%.2fm, %.2fm]",
                                groundHeight, minHeight, maxHeight));
                            
                            android.util.Log.i("PangolinViewer", "========== DIAGNOSTIC MODE ==========" );
                            android.util.Log.i("PangolinViewer", "All filters DISABLED to see full point cloud");
                            android.util.Log.i("PangolinViewer", "Check logcat for point coordinates and statistics");
                            android.util.Log.i("PangolinViewer", "=====================================");
                            
                            android.util.Log.d("PangolinViewer", String.format(
                                "Initializing grid map: size=%dx%d, resolution=%.3fm, origin=(%.2f, %.2f), range=%.2fm",
                                mapSize, mapSize, resolution, originX, originZ, maxRange));
                            
                            // 初始化地图生成器（使用动态计算的地面高度范围）
                            // 这样可以过滤掉墙壁和天花板上的冗余点，只保留地面附近的障碍物点
                            nativeInitGridMap(resolution, minHeight, maxHeight, mapSize, mapSize, originX, originZ);
                            
                            // 生成地图
                            byte[] mapData = nativeGenerateGridMap();
                            if (mapData == null) {
                                runOnUiThread(new Runnable() {
                                    @Override
                                    public void run() {
                                        android.widget.Toast.makeText(PangolinViewerActivity.this,
                                            "地图生成失败：没有点云数据", android.widget.Toast.LENGTH_SHORT).show();
                                    }
                                });
                                return;
                            }
                            
                            // 保存地图到文件
                            String dir = android.os.Environment.getExternalStoragePublicDirectory(
                                    android.os.Environment.DIRECTORY_PICTURES).getAbsolutePath();
                            String filePath = dir + "/SLAM_GridMap_" + System.currentTimeMillis() + ".png";
                            
                            final boolean saved = nativeSaveGridMap(filePath);
                            final String savedPath = filePath;
                            
                            runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    if (saved) {
                                        android.widget.Toast.makeText(PangolinViewerActivity.this,
                                            "2D地图已保存到:\n" + savedPath, 
                                            android.widget.Toast.LENGTH_LONG).show();
                                        android.util.Log.i("PangolinViewer", "Grid map saved to: " + savedPath);
                                    } else {
                                        android.widget.Toast.makeText(PangolinViewerActivity.this,
                                            "地图保存失败", android.widget.Toast.LENGTH_SHORT).show();
                                    }
                                }
                            });
                            
                        } catch (Exception e) {
                            android.util.Log.e("PangolinViewer", "Error generating grid map", e);
                            runOnUiThread(new Runnable() {
                                @Override
                                public void run() {
                                    android.widget.Toast.makeText(PangolinViewerActivity.this,
                                        "地图生成出错", android.widget.Toast.LENGTH_SHORT).show();
                                }
                            });
                        }
                    }
                }).start();
            }
        });
    }
    
    // OpenGL ES renderer for Pangolin-like 3D visualization
    private static class PangolinRenderer implements GLSurfaceView.Renderer {
        
        public void onSurfaceCreated(GL10 gl, EGLConfig config) {
            // Initialize OpenGL settings
            gl.glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            gl.glEnable(GL10.GL_DEPTH_TEST);
            gl.glEnable(GL10.GL_BLEND);
            gl.glBlendFunc(GL10.GL_SRC_ALPHA, GL10.GL_ONE_MINUS_SRC_ALPHA);
            
            // Initialize native viewer
            nativeInitViewer();
        }
        
        public void onDrawFrame(GL10 gl) {
            gl.glClear(GL10.GL_COLOR_BUFFER_BIT | GL10.GL_DEPTH_BUFFER_BIT);
            
            // Call native rendering function
            nativeRenderFrame();
        }
        
        public void onSurfaceChanged(GL10 gl, int width, int height) {
            gl.glViewport(0, 0, width, height);
            nativeSetViewport(width, height);
        }
    }
    
    // Native methods for Pangolin-like visualization
    private static native void nativeInitViewer();
    private static native void nativeRenderFrame();
    private static native void nativeSetViewport(int width, int height);
    public static native void nativeSetSLAMSystem(long slamPtr);
    private static native void nativeOnTouch(float deltaX, float deltaY);
    private static native void nativeOnScale(float scaleFactor);
    private static native void nativeResetView();
    private static native void nativeToggleAutoCenter();
    
    // XYZ axis control methods
    private static native void nativeRotateX(float angle);
    private static native void nativeRotateY(float angle);
    private static native void nativeZoom(float direction);
    
    // Tracking state monitoring
    private static native int nativeGetTrackingState();
    
    // Scale calibration methods
    private static native float nativeCalibrateScaleByHeight(float knownHeight);
    private static native float[] nativeGetScaleCalibrationStatus();
    private static native void nativeResetScaleCalibration();
    private static native float nativeEstimateCameraHeight();
    
    // 2D Grid Map generation methods
    private static native float[] nativeCalculateMapBounds();
    private static native float nativeEstimateGroundHeight();
    private static native void nativeInitGridMap(float resolution, float minHeight, float maxHeight,
                                                 int mapWidth, int mapHeight,
                                                 float originX, float originZ);
    private static native byte[] nativeGenerateGridMap();
    private static native byte[] nativeGetGridMapVisualization();
    private static native int[] nativeGetGridMapSize();
    private static native boolean nativeSaveGridMap(String filepath);
    
    /**
     * 显示尺度校正对话框
     */
    private void showScaleCalibrationDialog() {
        // 首先检查 SLAM 状态
        int trackingState = nativeGetTrackingState();
        if (trackingState != 2) {
            android.app.AlertDialog.Builder builder = new android.app.AlertDialog.Builder(this);
            builder.setTitle("⚠️ 无法进行尺度校正");
            builder.setMessage(
                "SLAM 系统当前状态不正常\n\n" +
                "状态代码: " + trackingState + "\n" +
                "0 = 未初始化\n" +
                "1 = 初始化中\n" +
                "2 = 正常跟踪 ✅\n" +
                "3 = 跟踪丢失\n\n" +
                "请确保 SLAM 系统已初始化并正常跟踪后再尝试校正"
            );
            builder.setPositiveButton("确定", null);
            builder.show();
            return;
        }
        
        // 估计当前相机高度
        final float estimatedHeight = nativeEstimateCameraHeight();
        
        // 获取当前校正状态
        float[] status = nativeGetScaleCalibrationStatus();
        boolean isCalibrated = status != null && status[0] > 0.5f;
        float currentScaleFactor = status != null ? status[1] : 1.0f;
        int calibrationCount = status != null ? (int)status[2] : 0;
        
        // 创建对话框
        android.app.AlertDialog.Builder builder = new android.app.AlertDialog.Builder(this);
        builder.setTitle("📏 相机高度尺度校正");
        
        // 创建输入框
        final android.widget.EditText input = new android.widget.EditText(this);
        input.setInputType(android.text.InputType.TYPE_CLASS_NUMBER | android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);
        input.setHint("例如: 1.20");
        input.setText("1.20");  // 默认值
        input.setSelectAllOnFocus(true);  // 点击时全选
        input.requestFocus();  // 自动聚焦
        
        // 创建布局
        android.widget.LinearLayout layout = new android.widget.LinearLayout(this);
        layout.setOrientation(android.widget.LinearLayout.VERTICAL);
        layout.setPadding(50, 20, 50, 20);
        
        // 说明文本 (简化版,更突出输入框)
        android.widget.TextView instructions = new android.widget.TextView(this);
        instructions.setText(
            "📊 当前状态: " + (isCalibrated ? "✅ 已校正" : "❌ 未校正") + 
            " | 因子: " + String.format("%.2f", currentScaleFactor) + 
            " | 次数: " + calibrationCount + "\n\n" +
            "📐 SLAM 估计高度: " + 
            (estimatedHeight > 0 ? String.format("%.3f 米", estimatedHeight) : "无法估计") + "\n\n" +
            "📝 请输入实际相机高度 (米):\n" +
            "   (用卷尺测量手机离地面的高度)"
        );
        instructions.setTextSize(14);
        instructions.setPadding(0, 0, 0, 15);
        
        // 输入框标签
        android.widget.TextView inputLabel = new android.widget.TextView(this);
        inputLabel.setText("👇 点击下方输入框修改高度:");
        inputLabel.setTextSize(15);
        inputLabel.setTextColor(0xFF2196F3);  // 蓝色
        inputLabel.setPadding(0, 10, 0, 8);
        inputLabel.setTypeface(null, android.graphics.Typeface.BOLD);
        
        // 设置输入框样式
        input.setTextSize(20);  // 更大的字体
        input.setTextColor(0xFF000000);  // 黑色
        input.setBackgroundColor(0xFFFFFFFF);  // 白色背景
        input.setPadding(20, 20, 20, 20);
        
        layout.addView(instructions);
        layout.addView(inputLabel);
        layout.addView(input);
        
        // 添加提示文本
        android.widget.TextView hint = new android.widget.TextView(this);
        hint.setText("\n💡 提示: 常见高度参考\n• 坐姿: 0.7m  • 站姿胸前: 1.2m  • 站姿眼睛: 1.6m");
        hint.setTextSize(12);
        hint.setTextColor(0xFF666666);
        hint.setPadding(0, 15, 0, 0);
        layout.addView(hint);
        
        builder.setView(layout);
        
        // 校正按钮
        builder.setPositiveButton("🔧 校正", new android.content.DialogInterface.OnClickListener() {
            @Override
            public void onClick(android.content.DialogInterface dialog, int which) {
                String heightStr = input.getText().toString().trim();
                if (heightStr.isEmpty()) {
                    android.widget.Toast.makeText(PangolinViewerActivity.this,
                        "请输入相机高度", android.widget.Toast.LENGTH_SHORT).show();
                    return;
                }
                
                try {
                    float knownHeight = Float.parseFloat(heightStr);
                    
                    // 验证输入合理性
                    if (knownHeight < 0.3f || knownHeight > 3.0f) {
                        android.app.AlertDialog.Builder warningBuilder = new android.app.AlertDialog.Builder(PangolinViewerActivity.this);
                        warningBuilder.setTitle("⚠️ 高度异常");
                        warningBuilder.setMessage(
                            "输入的高度 " + String.format("%.2f", knownHeight) + " 米似乎不合理\n\n" +
                            "正常的手持相机高度范围:\n" +
                            "• 坐姿: 0.6 - 0.9 米\n" +
                            "• 站姿: 1.0 - 1.5 米\n" +
                            "• 举高: 1.8 - 2.2 米\n\n" +
                            "是否继续使用 " + String.format("%.2f", knownHeight) + " 米?"
                        );
                        warningBuilder.setPositiveButton("继续", new android.content.DialogInterface.OnClickListener() {
                            @Override
                            public void onClick(android.content.DialogInterface d, int w) {
                                performScaleCalibration(knownHeight, estimatedHeight);
                            }
                        });
                        warningBuilder.setNegativeButton("取消", null);
                        warningBuilder.show();
                    } else {
                        performScaleCalibration(knownHeight, estimatedHeight);
                    }
                    
                } catch (NumberFormatException e) {
                    android.widget.Toast.makeText(PangolinViewerActivity.this,
                        "无效的数字格式", android.widget.Toast.LENGTH_SHORT).show();
                }
            }
        });
        
        // 重置按钮
        builder.setNeutralButton("🔄 重置", new android.content.DialogInterface.OnClickListener() {
            @Override
            public void onClick(android.content.DialogInterface dialog, int which) {
                nativeResetScaleCalibration();
                android.widget.Toast.makeText(PangolinViewerActivity.this,
                    "尺度校正已重置", android.widget.Toast.LENGTH_SHORT).show();
            }
        });
        
        builder.setNegativeButton("取消", null);
        builder.show();
    }
    
    /**
     * 执行尺度校正
     */
    private void performScaleCalibration(final float knownHeight, final float estimatedHeight) {
        new Thread(new Runnable() {
            @Override
            public void run() {
                android.util.Log.d("ScaleCalibration", 
                    String.format("Starting calibration: known=%.3f, estimated=%.3f", 
                    knownHeight, estimatedHeight));
                
                final float scaleFactor = nativeCalibrateScaleByHeight(knownHeight);
                
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        if (scaleFactor < 0) {
                            android.app.AlertDialog.Builder builder = new android.app.AlertDialog.Builder(PangolinViewerActivity.this);
                            builder.setTitle("❌ 校正失败");
                            builder.setMessage(
                                "尺度校正失败,可能的原因:\n\n" +
                                "1. SLAM 跟踪状态不正常\n" +
                                "2. 地图点数量不足\n" +
                                "3. 高度数据异常\n\n" +
                                "建议:\n" +
                                "• 确保 SLAM 已正常运行一段时间\n" +
                                "• 在纹理丰富的场景中采集数据\n" +
                                "• 查看 logcat 日志获取详细错误信息"
                            );
                            builder.setPositiveButton("确定", null);
                            builder.show();
                        } else {
                            // 校正成功
                            float adjustmentPercent = (scaleFactor - 1.0f) * 100.0f;
                            String adjustmentDir = adjustmentPercent > 0 ? "放大" : "缩小";
                            
                            android.app.AlertDialog.Builder builder = new android.app.AlertDialog.Builder(PangolinViewerActivity.this);
                            builder.setTitle("✅ 校正成功!");
                            builder.setMessage(
                                "尺度校正已完成\n\n" +
                                "📊 校正结果:\n" +
                                "• 已知高度: " + String.format("%.3f 米", knownHeight) + "\n" +
                                "• 估计高度: " + String.format("%.3f 米", estimatedHeight) + "\n" +
                                "• 校正因子: " + String.format("%.3f", scaleFactor) + "\n" +
                                "• 调整幅度: " + adjustmentDir + " " + String.format("%.1f%%", Math.abs(adjustmentPercent)) + "\n\n" +
                                "✨ 效果:\n" +
                                "• 所有地图点已按新尺度缩放\n" +
                                "• 后续建图将基于校正后的尺度\n" +
                                "• 重新生成 2D 地图以查看效果\n\n" +
                                (Math.abs(adjustmentPercent) > 50 ? 
                                    "⚠️ 调整幅度较大,建议:\n" +
                                    "1. 重新测量相机高度确认准确性\n" +
                                    "2. 检查地面是否平坦\n" +
                                    "3. 如有需要可再次校正\n" : "")
                            );
                            builder.setPositiveButton("确定", null);
                            builder.show();
                            
                            android.util.Log.i("ScaleCalibration", 
                                String.format("Calibration successful: factor=%.3f (%.1f%% adjustment)",
                                scaleFactor, adjustmentPercent));
                        }
                    }
                });
            }
        }).start();
    }
    
    static {
        System.loadLibrary("native-lib");
    }
}