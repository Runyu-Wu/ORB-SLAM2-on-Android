package com.example.ys.orbtest;

import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Camera;
import android.graphics.Color;
import android.graphics.PixelFormat;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.camera2.CameraAccessException;
import android.hardware.camera2.CameraCaptureSession;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraDevice;
import android.hardware.camera2.CameraManager;
import android.hardware.camera2.CaptureRequest;
import android.opengl.GLSurfaceView;
import android.os.Build;
import android.os.Bundle;

import androidx.annotation.NonNull;
import androidx.core.app.ActivityCompat;
import androidx.core.content.ContextCompat;//

import android.os.Environment;
import android.provider.Settings;
import android.util.Log;
import android.util.Range;
import android.view.MotionEvent;
import android.view.SurfaceView;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.widget.SeekBar;
import android.widget.TextView;
import android.widget.Toast;

import org.apache.commons.math3.linear.Array2DRowRealMatrix;
import org.apache.commons.math3.linear.RealMatrix;
import org.opencv.android.BaseLoaderCallback;
import org.opencv.android.CameraBridgeViewBase;
import org.opencv.android.LoaderCallbackInterface;
import org.opencv.android.OpenCVLoader;
import org.opencv.core.Core;
import org.opencv.core.Mat;
import org.opencv.android.CameraBridgeViewBase.CvCameraViewListener2;
import org.opencv.android.CameraBridgeViewBase.CvCameraViewFrame;
import org.opencv.imgcodecs.Imgcodecs;
import org.opencv.imgproc.Imgproc;

import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.util.Collections;

public class OrbTest extends Activity implements CameraBridgeViewBase.CvCameraViewListener2, SensorEventListener {

    private static final String TAG = "OrbTest::Activity@@JAVA";
//    private GLSurfaceView glSurfaceView;
    private CameraBridgeViewBase mOpenCvCameraView;
    private CameraManager mCameraManager;
    private CameraDevice mCameraDevice;
    private CaptureRequest.Builder mCaptureRequestBuilder;
    private CameraCaptureSession mCaptureSesssion;
    private long mCurrentExposureTime;
    private boolean time_selector;

    private SeekBar seek;
    private TextView myTextView;
    public static double SCALE = 1;
    private static long count = 0;
    private TextView FPSTextView;
    private TextView StateTextView;
    private static double FrameRate = 0;

    private BaseLoaderCallback mLoaderCallback = new BaseLoaderCallback(this) {
        @Override
        public void onManagerConnected(int status) {
            switch (status) {
                case LoaderCallbackInterface.SUCCESS: {
                    Log.i(TAG, "OpenCV loaded successfully");
                    mOpenCvCameraView.enableView();
                }
                break;
                default: {
                    super.onManagerConnected(status);
                }
                break;
            }
        }
    };


    /**
     * Called when the activity is first created.
     */
    @Override
    public void onCreate(Bundle savedInstanceState) {

        //get permission of carmera
        ActivityCompat.requestPermissions(this, new String[]{
                android.Manifest.permission.CAMERA,
                android.Manifest.permission.WRITE_EXTERNAL_STORAGE,
                android.Manifest.permission.READ_EXTERNAL_STORAGE
        }, 0);
        if (ContextCompat.checkSelfPermission(this, Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED)
            Toast.makeText(this.getApplicationContext(), "Camera permission Not Granted", Toast.LENGTH_LONG).show();
        else
            Toast.makeText(this.getApplicationContext(), "Camera permission Granted", Toast.LENGTH_LONG).show();

        if(Build.VERSION.SDK_INT < Build.VERSION_CODES.R || Environment.isExternalStorageManager()) {
            Toast.makeText(this, "get permission", Toast.LENGTH_SHORT).show();
        } else {
            AlertDialog.Builder builder = new AlertDialog.Builder(this)
                    .setMessage("need permission")
                    .setPositiveButton("accept", new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialogInterface, int i) {
                            Intent intent = new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION);
                            startActivity(intent);
                        }
                    });
            builder.show();
        }


        Log.i(TAG, "called onCreate");
//        MatrixState.set_projection_matrix(445f, 445f, 319.5f, 239.500000f, 850, 480, 0.01f, 100f);
        super.onCreate(savedInstanceState);
        //hide the status bar
        this.getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN);
        //hide the title bar
        this.requestWindowFeature(Window.FEATURE_NO_TITLE);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);

        setContentView(R.layout.activity_orb_test);

//        String filepath = "/sdcard/Download/SLAM/Calibration/mi6.yaml";
        String filepath = "/storage/emulated/0/SLAM/Calibration/mi6.yaml";
//        String mainpath = "main storage path:" + Environment.getExternalStorageDirectory();
//        Log.i(TAG, mainpath);

        try {
            readFileOnLine(filepath);
        } catch (Exception e) {
            e.printStackTrace();
        }

        if(Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
            mCameraManager = (CameraManager) getSystemService(Context.CAMERA_SERVICE);
        }

        mOpenCvCameraView = (CameraBridgeViewBase) findViewById(R.id.tutorial1_activity_java_surface_view);
//        mOpenCvCameraView.setMaxFrameSize(640, 480);
        mOpenCvCameraView.setMaxFrameSize(480, 640);
//        mOpenCvCameraView.setMaxFrameSize(1152, 864);
        mOpenCvCameraView.setVisibility(SurfaceView.VISIBLE);
        mOpenCvCameraView.setCvCameraViewListener(this);

        CameraManager cameraManager = (CameraManager) getSystemService(Context.CAMERA_SERVICE);
            try {
                String[] cameraIdList = cameraManager.getCameraIdList();
                for (String cameraId:cameraIdList) {
                    Log.e("camera ID", cameraId);
                }
            } catch (CameraAccessException e) {
                throw new RuntimeException(e);
            }


        //opengl图层
//        glSurfaceView = (GLSurfaceView) findViewById(R.id.glSurfaceView);
//        //OpenGL ES 2.0
//        glSurfaceView.setEGLContextClientVersion(2);
//        //设置透明背景
//        glSurfaceView.setEGLConfigChooser(8, 8, 8, 8, 16, 0);
//        glSurfaceView.getHolder().setFormat(PixelFormat.TRANSLUCENT);
////        final MyRender earthRender = new MyRender(this);
////        glSurfaceView.setRenderer(earthRender);
//        // 设置渲染模式为主动渲染
//        glSurfaceView.setRenderMode(GLSurfaceView.RENDERMODE_CONTINUOUSLY);
//        glSurfaceView.setZOrderOnTop(true);
//        glSurfaceView.setOnTouchListener(new View.OnTouchListener() {
//            @Override
//            public boolean onTouch(View v, MotionEvent event) {
//                if (event != null) {
//                    // Convert touch coordinates into normalized device
//                    // coordinates, keeping in mind that Android's Y
//                    // coordinates are inverted.
//                    final float normalizedX = ((event.getX() / (float) v.getWidth()) * 2 - 1) * 4f;
//                    final float normalizedY = (-((event.getY() / (float) v.getHeight()) * 2 - 1)) * 1.5f;
//
////                    if (event.getAction() == MotionEvent.ACTION_DOWN) {
////                        glSurfaceView.queueEvent(new Runnable() {
////                            @Override
////                            public void run() {
////                                earthRender.handleTouchPress(
////                                        normalizedX, normalizedY);
////                            }
////                        });
////                    } else if (event.getAction() == MotionEvent.ACTION_MOVE) {
////                        glSurfaceView.queueEvent(new Runnable() {
////                            @Override
////                            public void run() {
////                                earthRender.handleTouchDrag(
////                                        normalizedX, normalizedY);
////                            }
////                        });
////                    } else if (event.getAction() == MotionEvent.ACTION_UP) {
////                        glSurfaceView.queueEvent(new Runnable() {
////                            @Override
////                            public void run() {
////                                earthRender.handleTouchUp(
////                                        normalizedX, normalizedY);
////                            }
////                        });
////                    }
//
//                    return true;
//                } else {
//                    return false;
//                }
//            }
//        });


//        myTextView = (TextView) findViewById(R.id.myTextView);
//        seek = (SeekBar) findViewById(R.id.mySeekBar);
//        //初始化
//        seek.setProgress(60);
//        seek.setOnSeekBarChangeListener(seekListener);
//        myTextView.setText("当前值Scale为:" + SCALE);
//
//        FPSTextView = findViewById(R.id.FPSTextView);
//        StateTextView = findViewById(R.id.StateTextView);
    }

    @Override
    public void onPause() {
        super.onPause();
        if (mOpenCvCameraView != null)
            mOpenCvCameraView.disableView();

//        glSurfaceView.onPause();
    }

    @Override
    public void onResume() {
        super.onResume();
        if (!OpenCVLoader.initDebug()) {
            Log.d(TAG, "Internal OpenCV library not found. Using OpenCV Manager for initialization");
            OpenCVLoader.initAsync(OpenCVLoader.OPENCV_VERSION_3_0_0, this, mLoaderCallback);
        } else {
            Log.d(TAG, "OpenCV library found inside package. Using it!");
            mLoaderCallback.onManagerConnected(LoaderCallbackInterface.SUCCESS);
        }
//        glSurfaceView.onResume();
    }

    public void onDestroy() {
        super.onDestroy();
        if (mOpenCvCameraView != null)
            mOpenCvCameraView.disableView();

    }

//    private void setExposureTime(CameraDevice cameraDevice, long desiredExposure) {
//        try {
//            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) {
////                CameraCharacteristics characteristics = mCameraManager.getCameraCharacteristics(cameraDevice.getId());
//                CameraCharacteristics characteristics = mCameraManager.getCameraCharacteristics("0");
//                CaptureRequest.Builder captureBuilder = cameraDevice.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
//
//                Range<Long> exposureRange = characteristics.get(CameraCharacteristics.SENSOR_INFO_EXPOSURE_TIME_RANGE);
////                long minExposure = exposureRange.getLower();
////                long maxExposure = exposureRange.getUpper();
//
////                long desiredExposure = 30000;//units: nanoseconds
//                mCurrentExposureTime = desiredExposure;
//                Log.e("set exposure time", Long.toString(desiredExposure));
//
//                mCaptureRequestBuilder.set(CaptureRequest.SENSOR_EXPOSURE_TIME, desiredExposure);
//
//                cameraDevice.createCaptureSession(Collections.singletonList(mOpenCvCameraView.getHolder().getSurface()), new CameraCaptureSession.StateCallback() {
//                    @Override
//                    public void onConfigured(@NonNull CameraCaptureSession cameraCaptureSession) {
//                        try {
//                            mCaptureSesssion = cameraCaptureSession;
//                            mCaptureSesssion.setRepeatingRequest(mCaptureRequestBuilder.build(), null, null);
//                        } catch (CameraAccessException e) {
//                            e.printStackTrace();
//                        }
//                    }
//
//                    @Override
//                    public void onConfigureFailed(@NonNull CameraCaptureSession cameraCaptureSession) {
//                        //process when capture failed
//                    }
//                }, null);
//            }
//        } catch (CameraAccessException e) {
//            e.printStackTrace();
//        }
//    }
//
//    public void onCameraOpend(CameraDevice cameraDevice) {
//        mCameraDevice = cameraDevice;
//        setExposureTime(cameraDevice, 30000);
//        time_selector = true;
//    }

    public void onCameraViewStarted(int width, int height) {
//        Log.e("ExposureTime_start", String.valueOf(width));
//        setExposureTime(mCameraDevice, 10000);
//        if(mCameraDevice != null) {
//            if (time_selector) {
//                setExposureTime(mCameraDevice, 10000);
//                time_selector = false;
//            }
//            else {
//                setExposureTime(mCameraDevice, 30000);
//                time_selector = true;
//            }
//        }
    }

    public void onCameraViewStopped() {
    }

    // Used to load the 'native-lib' library on application startup.
    static {
        System.loadLibrary("native-lib");
    }


    private native float[] CVTest(long matAddr);  //调用 c++代码
    private native int GetSLAMstate();

    /**
     * 处理图像的函数，这个函数在相机刷新每一帧都会调用一次，而且每次的输入参数就是当前相机视图信息
     * * @param inputFrame
     * @return
     */
    public Mat onCameraFrame(CameraBridgeViewBase.CvCameraViewFrame inputFrame) {
//        if (time_selector) {
//            setExposureTime(mCameraDevice, 10000);
//            time_selector = false;
//        }
//        else {
//            setExposureTime(mCameraDevice, 30000);
//            time_selector = true;
//        }
//        Log.e("ExposureTime_frame", Long.toString(mCurrentExposureTime));
//
//        long process_start_time = System.currentTimeMillis();
//        Mat org_rgb = inputFrame.rgba();
//        Mat rgb = new Mat(org_rgb.height(), org_rgb.width()+150, org_rgb.type());
//        org_rgb.copyTo(rgb);
        Mat rgb = inputFrame.rgba();
//        Core.transpose(org_rgb, rgb);
//        Core.flip(rgb,rgb,0);
        float[] poseMatrix = CVTest(rgb.getNativeObjAddr()); //从slam系统获得相机位姿矩阵
        int int_state = GetSLAMstate();
        String State_text = "ORG";
        switch (GetSLAMstate()) {
//            case -1: {State_text = "SYSTEM NOT READY";}break;
//            case 0:  {State_text = "NO IMAGES YET";}break;
//            case 1:  {State_text = "SLAM NOT INITIALIZED";}break;
//            case 2:  {State_text = "SLAM ON";}break;
//            case 3:  {State_text = "SLAM LOST";}break;
            case -1: {
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        StateTextView.setText("SYSTEM NOT READY");
                        StateTextView.setTextColor(Color.RED);
                    }
                });}break;
            //                if (State_text == "SLAM ON")
//                    StateTextView.setTextColor(Color.GREEN);
            case 0:  {
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        StateTextView.setText("NO IMAGES YET");
                        StateTextView.setTextColor(Color.RED);
                    }
                });}break;
            case 1:  {
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        StateTextView.setText("SLAM NOT INITIALIZED");
                        StateTextView.setTextColor(Color.RED);
                    }
                });}break;
            case 2:  {
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        StateTextView.setText("Tracking");
                        StateTextView.setTextColor(Color.GREEN);
                    }
                });}break;
            case 3:  {
                runOnUiThread(new Runnable() {
                    @Override
                    public void run() {
                        StateTextView.setText("Tring Relocalize");
                        StateTextView.setTextColor(Color.RED);
                    }
                });}break;
            default:break;
        }
        runOnUiThread(new Runnable() {
            @Override
            public void run() {
                StateTextView.setText(State_text);
                StateTextView.setTextColor(Color.RED);
//                if (State_text == "SLAM ON")
//                    StateTextView.setTextColor(Color.GREEN);
            }
        });


        if (poseMatrix.length != 0) {
            double[][] pose = new double[4][4];
            System.out.println("one posematrix is below========");
            for (int i = 0; i < poseMatrix.length / 4; i++) {
                for (int j = 0; j < 4; j++) {

                    if (j == 3 && i != 3) {
                        pose[i][j] = poseMatrix[i * 4 + j] * SCALE;
                    } else {
                        pose[i][j] = poseMatrix[i * 4 + j];
                    }
                    System.out.print(pose[i][j] + "\t ");
                }

                System.out.print("\n");
            }

//            System.out.println("总共第" + count + "帧，缩放因子为==============" + SCALE);
////            double[][] R = new double[3][3];
//            double[] T = new double[3];
//
//            for (int i = 0; i < 3; i++) {
//                for (int j = 0; j < 3; j++) {
//                    R[i][j] = pose[i][j];
//                }
//            }
//            for (int i = 0; i < 3; i++) {
//                T[i] = pose[i][3];
//            }
//            RealMatrix rotation = new Array2DRowRealMatrix(R);
//            RealMatrix translation = new Array2DRowRealMatrix(T);
//            MatrixState.set_model_view_matrix(rotation, translation);
//
//            MyRender.flag = true;
//            count++;

        } else {
//            如果没有得到相机的位姿矩阵，就不画立方体
//            MyRender.flag = false;
        }

//        long process_end_time = System.currentTimeMillis();
//        FrameRate = 1000 / ((double) process_end_time - process_start_time);
//        runOnUiThread(new Runnable() {
//            @Override
//            public void run() {
//                FPSTextView.setText("FPS:" + (String.format("%.2f", FrameRate)) );
//            }
//        });

      CVTest(rgb.getNativeObjAddr());
        return rgb;
    }


    void printMatrix(RealMatrix input) {
        double matrixtoarray[][] = input.getData();
        for (int i = 0; i < matrixtoarray.length; i++) {
            for (int j = 0; j < matrixtoarray[0].length; j++) {
                System.out.print(matrixtoarray[i][j] + "\t");
            }
            System.out.print("\n");
        }
    }


    /**
     * 用于测试java读取文件权限的函数
     **/
    void readFileOnLine(String strFileName) throws Exception {
//
//        int REQUEST_EXTERNAL_STORAGE = 1;
//        String[] PERMISSIONS_STORAGE = {
//                Manifest.permission.READ_EXTERNAL_STORAGE,
//                Manifest.permission.WRITE_EXTERNAL_STORAGE
//        };
//        int permission = ActivityCompat.checkSelfPermission(OrbTest.this, Manifest.permission.WRITE_EXTERNAL_STORAGE);
//
//        if (permission != PackageManager.PERMISSION_GRANTED) {
//            // We don't have permission so prompt the user
//            ActivityCompat.requestPermissions(
//                    OrbTest.this,
//                    PERMISSIONS_STORAGE,
//                    REQUEST_EXTERNAL_STORAGE
//            );
//        }
//        FileInputStream fis = new FileInputStream(new File(strFileName));
//        StringBuffer sBuffer = new StringBuffer();
//        DataInputStream dataIO = new DataInputStream(fis);
//        String strLine = null;
//        while ((strLine = dataIO.readLine()) != null) {
//            Log.i(TAG, strLine + "++++++++++++++++++++//+++++++++++++++++++");
//        }
//        dataIO.close();
//        fis.close();
    }

    @Override
    public void onSensorChanged(SensorEvent sensorEvent) {

    }

    @Override
    public void onAccuracyChanged(Sensor sensor, int i) {

    }


//    private SeekBar.OnSeekBarChangeListener seekListener = new SeekBar.OnSeekBarChangeListener() {
//        @Override
//        public void onStopTrackingTouch(SeekBar seekBar) {
//            Log.i(TAG, "onStopTrackingTouch");
//        }
//
//        @Override
//        public void onStartTrackingTouch(SeekBar seekBar) {
//            Log.i(TAG, "onStartTrackingTouch");
//        }
//
//        @Override
//        public void onProgressChanged(SeekBar seekBar, int progress,
//                                      boolean fromUser) {
//            Log.i(TAG, "onProgressChanged");
//            if (progress > 50) {
//                SCALE = (progress - 50) * 10;
//            } else {
//                SCALE = (50 - progress) * 0.5;
//            }
//            myTextView.setText("当前值 为: " + SCALE);
//
//        }
//    };

}
