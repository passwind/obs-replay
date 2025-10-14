#pragma once

#include <QWidget>
#include <QTimer>
#include <QImage>
#include <obs.h>
#include <graphics/graphics.h>

class QPainter;
class OverlayManager;

class VideoPreviewWidget : public QWidget {
    Q_OBJECT

public:
    explicit VideoPreviewWidget(QWidget* parent = nullptr);
    ~VideoPreviewWidget();

    void setOverlayManager(OverlayManager* manager);
    void setRefreshRate(int fps);

public slots:
    void refreshVideo();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    void renderOverlays(QPainter* painter);
    obs_source_t* getCurrentProgramSource();
    void updateVideoInfo();
    
    // Video capture methods
    void initializeVideoCapture();
    void cleanupVideoCapture();
    bool captureVideoFrame();
    void convertFrameToQImage();

    OverlayManager* overlay_manager;
    QTimer* refresh_timer;
    obs_source_t* program_source;
    
    // Video dimensions
    uint32_t display_width;
    uint32_t display_height;
    
    // Video capture resources
    gs_texrender_t* texrender;
    gs_stagesurf_t* stagesurf;
    QImage current_frame;
    bool frame_ready;
    
    // Capture dimensions
    uint32_t capture_width;
    uint32_t capture_height;
};
