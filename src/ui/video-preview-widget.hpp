#pragma once

#include <QOpenGLWidget>
#include <QTimer>
#include <obs.h>

class OverlayManager;
class QPainter;

/**
 * OpenGL widget for rendering OBS video output with overlays
 * Displays the current Program scene with custom overlay content
 */
class VideoPreviewWidget : public QOpenGLWidget {
    Q_OBJECT
    
public:
    explicit VideoPreviewWidget(QWidget* parent = nullptr);
    ~VideoPreviewWidget();
    
    void setOverlayManager(OverlayManager* manager);
    void setRefreshRate(int fps);
    
public slots:
    void refreshVideo();
    
protected:
    void initializeGL() override;
    void paintGL() override;
    void resizeGL(int width, int height) override;
    void paintEvent(QPaintEvent* event) override;
    
private:
    OverlayManager* overlay_manager;
    QTimer* refresh_timer;
    obs_source_t* program_source;
    uint32_t display_width;
    uint32_t display_height;
    bool gl_initialized;
    
    void renderVideoSource();
    void renderOverlays();
    obs_source_t* getCurrentProgramSource();
    void updateVideoInfo();
};
