#include <QApplication>
#include <QSurfaceFormat>
#include <QVTKOpenGLNativeWidget.h>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    // 1. 设置 OpenGL 属性 (必须在创建 QApplication 之前或紧随其后)
    QSurfaceFormat::setDefaultFormat(QVTKOpenGLNativeWidget::defaultFormat());

    // 2. 先创建 QApplication
    QApplication app(argc, argv);

    // 3. 此时主窗口及其内部的 VTK 控件才能安全初始化
    MainWindow window;
    window.show();

    return app.exec();
}