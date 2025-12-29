#pragma once

#include <QMainWindow>
#include <vtkSmartPointer.h>

// 前向声明，减少头文件依赖
class vtkGenericOpenGLRenderWindow;
class vtkRenderer;
class QVTKOpenGLNativeWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void setupUi();
    void createOccShapeAndRender();

private:
    QVTKOpenGLNativeWidget* m_vtkWidget;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_renderWindow;
    vtkSmartPointer<vtkRenderer> m_renderer;
};