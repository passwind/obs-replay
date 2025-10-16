#include "config-dialog.hpp"
#include "overlay-manager.hpp"
#include <QtWidgets/QListWidget>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QLabel>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QColorDialog>
#include <QtWidgets/QInputDialog>
#include <QtWidgets/QComboBox>

ConfigDialog::ConfigDialog(OverlayManager* manager, QWidget* parent)
    : QDialog(parent)
    , overlay_manager(manager)
    , current_color(Qt::white) {
    
    setWindowTitle("Stream Monitor Configuration");
    setModal(true);
    resize(600, 400);
    
    setupUI();
    setupConnections();
    updateOverlayList();
}

ConfigDialog::~ConfigDialog() {
}

void ConfigDialog::setupUI() {
    QVBoxLayout* main_layout = new QVBoxLayout(this);
    
    // Create horizontal layout for list and details
    QHBoxLayout* content_layout = new QHBoxLayout();
    
    // Left side - Overlay list
    QGroupBox* list_group = new QGroupBox("Overlays");
    QVBoxLayout* list_layout = new QVBoxLayout(list_group);
    
    overlay_list = new QListWidget();
    overlay_list->setMaximumWidth(200);
    list_layout->addWidget(overlay_list);
    
    QHBoxLayout* list_buttons_layout = new QHBoxLayout();
    add_button = new QPushButton("Add");
    remove_button = new QPushButton("Remove");
    list_buttons_layout->addWidget(add_button);
    list_buttons_layout->addWidget(remove_button);
    list_layout->addLayout(list_buttons_layout);
    
    content_layout->addWidget(list_group);
    
    // Right side - Overlay details
    QGroupBox* details_group = new QGroupBox("Overlay Properties");
    QFormLayout* details_layout = new QFormLayout(details_group);
    
    id_edit = new QLineEdit();
    id_edit->setReadOnly(true);
    details_layout->addRow("ID:", id_edit);
    
    // Type selection
    type_combo = new QComboBox();
    type_combo->addItem("Text");
    type_combo->addItem("Source");
    details_layout->addRow("Type:", type_combo);

    content_edit = new QLineEdit();
    details_layout->addRow("Content:", content_edit);
    
    position_x_spin = new QSpinBox();
    position_x_spin->setRange(-9999, 9999);
    details_layout->addRow("Position X:", position_x_spin);
    
    position_y_spin = new QSpinBox();
    position_y_spin->setRange(-9999, 9999);
    details_layout->addRow("Position Y:", position_y_spin);
    
    font_size_spin = new QSpinBox();
    font_size_spin->setRange(8, 72);
    font_size_spin->setValue(16);
    details_layout->addRow("Font Size:", font_size_spin);
    
    color_button = new QPushButton();
    color_button->setMinimumHeight(30);
    updateColorButton();
    details_layout->addRow("Color:", color_button);
    
    visible_checkbox = new QCheckBox();
    visible_checkbox->setChecked(true);
    details_layout->addRow("Visible:", visible_checkbox);

    // Source overlay fields
    source_name_edit = new QLineEdit();
    details_layout->addRow("Source Name:", source_name_edit);

    rect_x_spin = new QSpinBox();
    rect_y_spin = new QSpinBox();
    rect_w_spin = new QSpinBox();
    rect_h_spin = new QSpinBox();
    rect_x_spin->setRange(-9999, 9999);
    rect_y_spin->setRange(-9999, 9999);
    rect_w_spin->setRange(0, 9999);
    rect_h_spin->setRange(0, 9999);
    details_layout->addRow("Rect X:", rect_x_spin);
    details_layout->addRow("Rect Y:", rect_y_spin);
    details_layout->addRow("Rect W:", rect_w_spin);
    details_layout->addRow("Rect H:", rect_h_spin);
    
    content_layout->addWidget(details_group);
    main_layout->addLayout(content_layout);
    
    // Bottom buttons
    QHBoxLayout* button_layout = new QHBoxLayout();
    apply_button = new QPushButton("Apply");
    reset_button = new QPushButton("Reset to Defaults");
    close_button = new QPushButton("Close");
    
    button_layout->addWidget(apply_button);
    button_layout->addWidget(reset_button);
    button_layout->addStretch();
    button_layout->addWidget(close_button);
    
    main_layout->addLayout(button_layout);
    
    // Initially disable details
    details_group->setEnabled(false);
}

void ConfigDialog::setupConnections() {
    connect(add_button, &QPushButton::clicked, this, &ConfigDialog::onAddOverlay);
    connect(remove_button, &QPushButton::clicked, this, &ConfigDialog::onRemoveOverlay);
    connect(overlay_list, &QListWidget::currentTextChanged, this, &ConfigDialog::onOverlaySelectionChanged);
    
    connect(type_combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(content_edit, &QLineEdit::textChanged, this, &ConfigDialog::onOverlayDataChanged);
    connect(position_x_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(position_y_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(font_size_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(visible_checkbox, &QCheckBox::toggled, this, &ConfigDialog::onOverlayDataChanged);
    connect(color_button, &QPushButton::clicked, this, &ConfigDialog::onColorButtonClicked);
    connect(source_name_edit, &QLineEdit::textChanged, this, &ConfigDialog::onOverlayDataChanged);
    connect(rect_x_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(rect_y_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(rect_w_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    connect(rect_h_spin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ConfigDialog::onOverlayDataChanged);
    
    connect(apply_button, &QPushButton::clicked, this, &ConfigDialog::onApplyChanges);
    connect(reset_button, &QPushButton::clicked, this, &ConfigDialog::onResetToDefaults);
    connect(close_button, &QPushButton::clicked, this, &QDialog::accept);
}

void ConfigDialog::onAddOverlay() {
    bool ok;
    QString id = QInputDialog::getText(this, "Add Overlay", "Overlay ID:", QLineEdit::Normal, "", &ok);
    
    if (ok && !id.isEmpty()) {
        if (overlay_manager->getOverlayIds().contains(id)) {
            QMessageBox::warning(this, "Error", "An overlay with this ID already exists.");
            return;
        }
        
        OverlayManager::OverlayItem item;
        item.id = id;
        item.type = OverlayManager::OverlayType::Text;
        item.content = "New Overlay";
        item.position = QPoint(10, 10);
        item.color = Qt::white;
        item.fontSize = 16;
        item.visible = true;
        
        overlay_manager->addOverlay(item);
        updateOverlayList();
        
        // Select the new item
        for (int i = 0; i < overlay_list->count(); ++i) {
            if (overlay_list->item(i)->text() == id) {
                overlay_list->setCurrentRow(i);
                break;
            }
        }
    }
}

void ConfigDialog::onRemoveOverlay() {
    QString current_id = overlay_list->currentItem() ? overlay_list->currentItem()->text() : QString();
    if (current_id.isEmpty()) {
        return;
    }
    
    int ret = QMessageBox::question(this, "Remove Overlay", 
                                   QString("Are you sure you want to remove overlay '%1'?").arg(current_id),
                                   QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        overlay_manager->removeOverlay(current_id);
        updateOverlayList();
        clearOverlayDetails();
    }
}

void ConfigDialog::onOverlaySelectionChanged() {
    QString selected_id = overlay_list->currentItem() ? overlay_list->currentItem()->text() : QString();
    current_overlay_id = selected_id;
    
    if (selected_id.isEmpty()) {
        clearOverlayDetails();
        return;
    }
    
    updateOverlayDetails();
}

void ConfigDialog::onApplyChanges() {
    applyOverlayChanges();
    overlay_manager->saveConfig();
    QMessageBox::information(this, "Success", "Configuration saved successfully.");
}

void ConfigDialog::onResetToDefaults() {
    int ret = QMessageBox::question(this, "Reset to Defaults", 
                                   "This will remove all custom overlays and restore defaults. Continue?",
                                   QMessageBox::Yes | QMessageBox::No);
    
    if (ret == QMessageBox::Yes) {
        // Clear all overlays
        QStringList ids = overlay_manager->getOverlayIds();
        for (const QString& id : ids) {
            overlay_manager->removeOverlay(id);
        }
        
        // This will recreate defaults
        overlay_manager->setupDefaultOverlays();
        updateOverlayList();
        clearOverlayDetails();
    }
}

void ConfigDialog::onColorButtonClicked() {
    QColor color = QColorDialog::getColor(current_color, this, "Select Overlay Color");
    if (color.isValid()) {
        current_color = color;
        updateColorButton();
        onOverlayDataChanged();
    }
}

void ConfigDialog::onOverlayDataChanged() {
    if (!current_overlay_id.isEmpty()) {
        applyOverlayChanges();
    }
}

void ConfigDialog::updateOverlayList() {
    overlay_list->clear();
    QStringList ids = overlay_manager->getOverlayIds();
    for (const QString& id : ids) {
        overlay_list->addItem(id);
    }
}

void ConfigDialog::updateOverlayDetails() {
    if (current_overlay_id.isEmpty()) {
        return;
    }
    
    OverlayManager::OverlayItem item = overlay_manager->getOverlay(current_overlay_id);
    
    id_edit->setText(item.id);
    if (item.type == OverlayManager::OverlayType::Text) {
        type_combo->setCurrentIndex(0);
        content_edit->setText(item.content);
        position_x_spin->setValue(item.position.x());
        position_y_spin->setValue(item.position.y());
        font_size_spin->setValue(item.fontSize);
        current_color = item.color;
    } else {
        type_combo->setCurrentIndex(1);
        source_name_edit->setText(item.sourceName);
        rect_x_spin->setValue(item.rect.x());
        rect_y_spin->setValue(item.rect.y());
        rect_w_spin->setValue(item.rect.width());
        rect_h_spin->setValue(item.rect.height());
    }
    visible_checkbox->setChecked(item.visible);
    updateColorButton();
    
    // Enable details group
    id_edit->parentWidget()->setEnabled(true);
}

void ConfigDialog::applyOverlayChanges() {
    if (current_overlay_id.isEmpty()) {
        return;
    }
    
    OverlayManager::OverlayItem item;
    item.id = current_overlay_id;
    item.visible = visible_checkbox->isChecked();
    if (type_combo->currentIndex() == 1) {
        // Source overlay
        item.type = OverlayManager::OverlayType::Source;
        item.sourceName = source_name_edit->text();
        item.rect = QRect(rect_x_spin->value(), rect_y_spin->value(), rect_w_spin->value(), rect_h_spin->value());
    } else {
        // Text overlay
        item.type = OverlayManager::OverlayType::Text;
        item.content = content_edit->text();
        item.position = QPoint(position_x_spin->value(), position_y_spin->value());
        item.fontSize = font_size_spin->value();
        item.color = current_color;
    }
    
    overlay_manager->updateOverlay(current_overlay_id, item);

    // Removed URL application for Browser Source per request
}

void ConfigDialog::clearOverlayDetails() {
    current_overlay_id.clear();
    id_edit->clear();
    content_edit->clear();
    source_name_edit->clear();
    
    position_x_spin->setValue(0);
    position_y_spin->setValue(0);
    rect_x_spin->setValue(0);
    rect_y_spin->setValue(0);
    rect_w_spin->setValue(0);
    rect_h_spin->setValue(0);
    font_size_spin->setValue(16);
    visible_checkbox->setChecked(true);
    current_color = Qt::white;
    updateColorButton();
    
    // Disable details group
    id_edit->parentWidget()->setEnabled(false);
}

void ConfigDialog::updateColorButton() {
    QString style = QString("background-color: %1; border: 1px solid #ccc;").arg(current_color.name());
    color_button->setStyleSheet(style);
    color_button->setText(current_color.name());
}
