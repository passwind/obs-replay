#include "video-preview-widget.hpp"
#include "overlay-manager.hpp"
#include <obs-frontend-api.h>
#include <QTimer>
#include <QPainter>
#include <QResizeEvent>

VideoPreviewWidget::VideoPreviewWidget(QWidget* parent)
    : QWidget(parent)
    , overlay_manager(nullptr)
    , refresh_timer(new QTimer(this))
    , program_source(nullptr)
    , display_width(1920)
    , display_height(1080)
    , texrender(nullptr)
    , stagesurf(nullptr)
    , frame_ready(false)
    , capture_width(1920)
    , capture_height(1080) {
    
    // Set up refresh timer
    refresh_timer->setInterval(33); // ~30 FPS
    connect(refresh_timer, &QTimer::timeout, this, &VideoPreviewWidget::refreshVideo);
    refresh_timer->start();
    
    // Set minimum size
    setMinimumSize(320, 180);
    
    // Enable automatic background filling
    setAutoFillBackground(true);
    
    // Initialize video capture
    initializeVideoCapture();
}

VideoPreviewWidget::~VideoPreviewWidget() {
    if (refresh_timer) {
        refresh_timer->stop();
    }
    
    cleanupVideoCapture();
    
    if (program_source) {
        obs_source_release(program_source);
        program_source = nullptr;
    }
}

void VideoPreviewWidget::initializeVideoCapture() {
    obs_enter_graphics();
    
    // Create texture render target
    texrender = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
    
    // Create staging surface for reading pixels
    stagesurf = gs_stagesurface_create(capture_width, capture_height, GS_BGRA);
    
    obs_leave_graphics();
}

void VideoPreviewWidget::cleanupVideoCapture() {
    obs_enter_graphics();
    
    if (texrender) {
        gs_texrender_destroy(texrender);
        texrender = nullptr;
    }
    
    if (stagesurf) {
        gs_stagesurface_destroy(stagesurf);
        stagesurf = nullptr;
    }
    
    obs_leave_graphics();
}

void VideoPreviewWidget::setOverlayManager(OverlayManager* manager) {
    overlay_manager = manager;
    if (overlay_manager) {
        connect(overlay_manager, &OverlayManager::overlaysChanged,
                this, QOverload<>::of(&VideoPreviewWidget::update));
    }
}

void VideoPreviewWidget::setRefreshRate(int fps) {
    if (fps > 0 && fps <= 60) {
        refresh_timer->setInterval(1000 / fps);
    }
}

void VideoPreviewWidget::refreshVideo() {
    // Update program source reference
    obs_source_t* current_source = getCurrentProgramSource();
    if (current_source != program_source) {
        if (program_source) {
            obs_source_release(program_source);
        }
        program_source = current_source;
        if (program_source) {
            program_source = obs_source_get_ref(program_source);
        }
    }
    
    updateVideoInfo();
    
    // Capture video frame
    if (program_source && captureVideoFrame()) {
        convertFrameToQImage();
    }
    
    update();
}

bool VideoPreviewWidget::captureVideoFrame() {
    if (!program_source || !texrender || !stagesurf) {
        return false;
    }
    
    obs_enter_graphics();
    
    // Begin rendering to texture
    if (!gs_texrender_begin(texrender, capture_width, capture_height)) {
        obs_leave_graphics();
        return false;
    }
    
    // Clear the render target
    struct vec4 clear_color = {0.0f, 0.0f, 0.0f, 1.0f};
    gs_clear(GS_CLEAR_COLOR, &clear_color, 0.0f, 0);
    
    // Set up viewport
    gs_set_viewport(0, 0, capture_width, capture_height);
    
    // Render the source
    obs_source_video_render(program_source);
    
    // End rendering
    gs_texrender_end(texrender);
    
    // Get the rendered texture
    gs_texture_t* tex = gs_texrender_get_texture(texrender);
    if (tex) {
        // Copy texture to staging surface for CPU access
        gs_stage_texture(stagesurf, tex);
    }
    
    obs_leave_graphics();
    
    return tex != nullptr;
}

void VideoPreviewWidget::convertFrameToQImage() {
    if (!stagesurf) {
        return;
    }
    
    obs_enter_graphics();
    
    uint8_t* data;
    uint32_t linesize;
    
    if (gs_stagesurface_map(stagesurf, &data, &linesize)) {
        // Create QImage from the pixel data
        // OBS uses BGRA format, Qt expects RGBA, so we need to convert
        current_frame = QImage(capture_width, capture_height, QImage::Format_ARGB32);
        
        for (uint32_t y = 0; y < capture_height; y++) {
            uint8_t* src_line = data + (y * linesize);
            QRgb* dst_line = reinterpret_cast<QRgb*>(current_frame.scanLine(y));
            
            for (uint32_t x = 0; x < capture_width; x++) {
                uint8_t b = src_line[x * 4 + 0];
                uint8_t g = src_line[x * 4 + 1];
                uint8_t r = src_line[x * 4 + 2];
                uint8_t a = src_line[x * 4 + 3];
                
                dst_line[x] = qRgba(r, g, b, a);
            }
        }
        
        frame_ready = true;
        gs_stagesurface_unmap(stagesurf);
    }
    
    obs_leave_graphics();
}

void VideoPreviewWidget::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    
    // Fill background with black
    painter.fillRect(event->rect(), Qt::black);
    
    // Render video frame if available
    if (frame_ready && !current_frame.isNull()) {
        // Calculate aspect ratio preserving dimensions
        int widget_width = width();
        int widget_height = height();
        float video_aspect = (float)current_frame.width() / (float)current_frame.height();
        float widget_aspect = (float)widget_width / (float)widget_height;
        
        int render_width, render_height;
        int offset_x = 0, offset_y = 0;
        
        if (video_aspect > widget_aspect) {
            // Video is wider than widget
            render_width = widget_width;
            render_height = (int)(widget_width / video_aspect);
            offset_y = (widget_height - render_height) / 2;
        } else {
            // Video is taller than widget
            render_height = widget_height;
            render_width = (int)(widget_height * video_aspect);
            offset_x = (widget_width - render_width) / 2;
        }
        
        // Draw the video frame
        QRect video_rect(offset_x, offset_y, render_width, render_height);
        painter.drawImage(video_rect, current_frame);
    } else if (program_source) {
        // Draw placeholder while waiting for frame
        int widget_width = width();
        int widget_height = height();
        float video_aspect = (float)display_width / (float)display_height;
        float widget_aspect = (float)widget_width / (float)widget_height;
        
        int render_width, render_height;
        int offset_x = 0, offset_y = 0;
        
        if (video_aspect > widget_aspect) {
            render_width = widget_width;
            render_height = (int)(widget_width / video_aspect);
            offset_y = (widget_height - render_height) / 2;
        } else {
            render_height = widget_height;
            render_width = (int)(widget_height * video_aspect);
            offset_x = (widget_width - render_width) / 2;
        }
        
        QRect video_rect(offset_x, offset_y, render_width, render_height);
        painter.fillRect(video_rect, QColor(64, 64, 64)); // Dark gray placeholder
        
        // Draw border
        painter.setPen(QPen(Qt::white, 1));
        painter.drawRect(video_rect);
        
        // Draw text indicating this is loading
        painter.setPen(Qt::white);
        painter.drawText(video_rect, Qt::AlignCenter, "Loading Video...");
    }
    
    // Render overlays
    renderOverlays(&painter);
}

void VideoPreviewWidget::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    
    // Update display dimensions
    display_width = event->size().width();
    display_height = event->size().height();
    
    // Update video info when size changes
    updateVideoInfo();
}

void VideoPreviewWidget::renderOverlays(QPainter* painter) {
    if (!overlay_manager) {
        return;
    }
    
    overlay_manager->renderOverlays(painter, size());
}

obs_source_t* VideoPreviewWidget::getCurrentProgramSource() {
    obs_source_t* source = obs_frontend_get_current_scene();
    if (!source) {
        return nullptr;
    }
    
    if (!obs_source_active(source)) {
        obs_source_release(source);
        return nullptr;
    }
    
    return source;
}

void VideoPreviewWidget::updateVideoInfo() {
    struct obs_video_info ovi;
    if (obs_get_video_info(&ovi)) {
        // Update capture dimensions if they changed
        if (capture_width != ovi.base_width || capture_height != ovi.base_height) {
            capture_width = ovi.base_width;
            capture_height = ovi.base_height;
            
            // Recreate capture resources with new dimensions
            cleanupVideoCapture();
            initializeVideoCapture();
            frame_ready = false; // Reset frame state
        }
        
        display_width = ovi.base_width;
        display_height = ovi.base_height;
    }
}
