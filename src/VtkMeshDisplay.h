// VtkMeshDisplay.h
#ifndef VTKMESHDISPLAY_H
#define VTKMESHDISPLAY_H

#include "InpMeshReader.h"
#include <vtkSmartPointer.h>
#include <vtkUnstructuredGrid.h>
#include <vtkRenderer.h>
#include <vtkDataSetMapper.h>
#include <vtkActor.h>
#include <vtkProperty.h>
#include <vtkExtractEdges.h>
#include <vtkShrinkFilter.h>
#include <vtkTriangleFilter.h>
#include <vtkCamera.h>
#include <iostream>
#include <memory>

namespace Fem {

    class VtkMeshDisplay {
    public:
        VtkMeshDisplay() = default;

        // 使用外部渲染器的构造函数
        explicit VtkMeshDisplay(vtkRenderer* renderer) : m_renderer(renderer) {}

        ~VtkMeshDisplay() = default;

        // 主要显示函数
        void displayMesh(const MeshData& mesh_data);

        // 设置渲染器
        void setRenderer(vtkRenderer* renderer) {
            m_renderer = renderer;
        }

        // 获取创建的actor（用于后续控制）
        vtkSmartPointer<vtkActor> getMeshActor() { return m_mesh_actor; }
        vtkSmartPointer<vtkActor> getEdgeActor() { return m_edge_actor; }
        vtkSmartPointer<vtkUnstructuredGrid> getGrid() { return m_grid; }

        // 显示选项
        void setEdgeDisplay(bool show_edges) { m_show_edges = show_edges; }
        void setWireframe(bool wireframe) { m_wireframe = wireframe; }
        void setShowBackface(bool show_backface) { m_show_backface = show_backface; }
        void setShrinkFactor(double factor) { m_shrink_factor = factor; }
        void setVisibility(bool visible);

        // 颜色选项
        void setMeshColor(double r, double g, double b) {
            m_mesh_color[0] = r; m_mesh_color[1] = g; m_mesh_color[2] = b;
            if (m_mesh_actor) {
                m_mesh_actor->GetProperty()->SetColor(r, g, b);
            }
        }

        void setEdgeColor(double r, double g, double b) {
            m_edge_color[0] = r; m_edge_color[1] = g; m_edge_color[2] = b;
            if (m_edge_actor) {
                m_edge_actor->GetProperty()->SetColor(r, g, b);
            }
        }

        // 移除网格
        void removeMesh();

    private:
        // 从网格数据创建VTK网格
        vtkSmartPointer<vtkUnstructuredGrid> createVtkGrid(const MeshData& mesh_data);

        // 设置渲染管线
        void setupPipeline();

        // 显示设置
        bool m_show_edges = false;
        bool m_wireframe = false;
        bool m_show_backface = false;
        double m_shrink_factor = 0.0;

        // 颜色
        double m_mesh_color[3] = {0.8, 0.8, 1.0};
        double m_edge_color[3] = {0.0, 0.0, 0.0};

        // VTK对象
        vtkSmartPointer<vtkRenderer> m_renderer;  // 外部传入的渲染器
        vtkSmartPointer<vtkUnstructuredGrid> m_grid;
        vtkSmartPointer<vtkActor> m_mesh_actor;
        vtkSmartPointer<vtkActor> m_edge_actor;
    };

} // namespace Fem

#endif // VTKMESHDISPLAY_H