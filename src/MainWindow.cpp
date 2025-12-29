#include "MainWindow.h"

#include <QVBoxLayout>
#include <QWidget>

// VTK Headers
#include <QVTKOpenGLNativeWidget.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkCamera.h>
#include <vtkInteractorStyleTrackballCamera.h>
#include <gp_Trsf.hxx>                  // 变换矩阵
#include <gp_Vec.hxx>                   // 向量
#include <BRepBuilderAPI_Transform.hxx> // <--- 关键缺少这一个
// OpenCascade Headers
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx> // 演示一下圆柱体
#include <BRepAlgoAPI_Cut.hxx>          // 演示一下布尔运算
#include <TopoDS_Shape.hxx>

// OCC-VTK Bridge (IVtk)
#include <IVtkOCC_Shape.hxx>
#include <IVtkTools_ShapeDataSource.hxx>
#include "InpMeshReader.h"
#include "VtkMeshDisplay.h"
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), m_vtkWidget(nullptr)
{
    setupUi();
    createOccShapeAndRender();
}

MainWindow::~MainWindow()
{
    // 智能指针会自动处理 VTK 对象的清理，无需手动 delete
}

void MainWindow::setupUi()
{
    QWidget* centralWidget = new QWidget(this);
    this->setCentralWidget(centralWidget);

    QVBoxLayout* layout = new QVBoxLayout(centralWidget);
    layout->setContentsMargins(0, 0, 0, 0); // 让 3D 窗口充满

    // 1. 创建 QVTKOpenGLNativeWidget
    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    layout->addWidget(m_vtkWidget);

    // 2. 设置渲染窗口
    m_renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    m_vtkWidget->setRenderWindow(m_renderWindow);

    // 3. 设置渲染器
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderer->SetBackground(0.15, 0.15, 0.15); // 深灰色背景
    m_renderWindow->AddRenderer(m_renderer);
}

void MainWindow::createOccShapeAndRender()
{
#if 0
    // =========================================================
    // 1. OpenCascade 建模: 做一个带孔的立方体 (布尔运算)
    // =========================================================
    TopoDS_Shape box = BRepPrimAPI_MakeBox(100.0, 100.0, 10.0).Shape();
    TopoDS_Shape cyl = BRepPrimAPI_MakeCylinder(40.0, 20.0).Shape(); // 半径40，高20

    // 移动圆柱体到立方体中心
    gp_Trsf trsf;
    trsf.SetTranslation(gp_Vec(50, 50, -5));
    BRepBuilderAPI_Transform transform(cyl, trsf);

    // 布尔切除 (Box - Cylinder)
    BRepAlgoAPI_Cut cutter(box, transform.Shape());
    cutter.Build();

    TopoDS_Shape finalShape = cutter.Shape();

    // =========================================================
    // 2. OCC -> VTK 转换 (IVtk)
    // =========================================================
    IVtkOCC_Shape::Handle wrappedShape = new IVtkOCC_Shape(finalShape);

    vtkSmartPointer<IVtkTools_ShapeDataSource> occSource =
        vtkSmartPointer<IVtkTools_ShapeDataSource>::New();
    occSource->SetShape(wrappedShape);

    // =========================================================
    // 3. VTK 渲染管线
    // =========================================================
    vtkSmartPointer<vtkPolyDataMapper> mapper =
        vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(occSource->GetOutputPort());

    vtkSmartPointer<vtkActor> actor = vtkSmartPointer<vtkActor>::New();
    actor->SetMapper(mapper);
    actor->GetProperty()->SetColor(0.6, 0.8, 0.9); // 浅蓝色

    m_renderer->AddActor(actor);
#else
    Fem::InpMeshReader reader;
    std::string filename = "F:\\Example folder\\LearningProjects\\FreeCAD\\FreeCAD\\src\\Mod\\Fem\\femtest\\data\\calculix\\constraint_tie.inp";
    Fem::MeshData mesh_data = reader.readInpFile(filename);

    if (reader.hasError()) {
        std::cerr << "Error reading file: " << reader.getErrorMessage() << std::endl;
        return;
    }

    std::cout << "Successfully read " << mesh_data.nodes.size() << " nodes" << std::endl;
    std::cout << "Elements breakdown:" << std::endl;
    std::cout << "  Tria3: " << mesh_data.tria3.size() << std::endl;
    std::cout << "  Tria6: " << mesh_data.tria6.size() << std::endl;
    std::cout << "  Quad4: " << mesh_data.quad4.size() << std::endl;
    std::cout << "  Quad8: " << mesh_data.quad8.size() << std::endl;
    std::cout << "  Tetra4: " << mesh_data.tetra4.size() << std::endl;
    std::cout << "  Tetra10: " << mesh_data.tetra10.size() << std::endl;
    std::cout << "  Hexa8: " << mesh_data.hexa8.size() << std::endl;
    std::cout << "  Hexa20: " << mesh_data.hexa20.size() << std::endl;
    std::cout << "  Penta6: " << mesh_data.penta6.size() << std::endl;
    std::cout << "  Penta15: " << mesh_data.penta15.size() << std::endl;
    std::cout << "  Seg2: " << mesh_data.seg2.size() << std::endl;
    std::cout << "  Seg3: " << mesh_data.seg3.size() << std::endl;

    // 2. 创建VTK显示器
    // 创建网格显示器，传入现有的渲染器
    Fem::VtkMeshDisplay mesh_display(m_renderer);

    // 配置显示选项
    mesh_display.setEdgeDisplay(true);
    mesh_display.setEdgeColor(0.2, 0.2, 0.2);
    mesh_display.setMeshColor(0.7, 0.8, 0.9);
    mesh_display.setWireframe(false);

    // 显示网格
    mesh_display.displayMesh(mesh_data);
#endif
    // 设置交互样式
    vtkSmartPointer<vtkInteractorStyleTrackballCamera> style =
        vtkSmartPointer<vtkInteractorStyleTrackballCamera>::New();
    m_vtkWidget->interactor()->SetInteractorStyle(style);

    m_renderer->ResetCamera();
    m_renderWindow->Render();
}