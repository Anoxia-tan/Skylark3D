// VtkMeshDisplay.cpp (修复版本)

#include "VtkMeshDisplay.h"
#include <vtkVersion.h>
#include <vtkCellArray.h>
#include <vtkPoints.h>
#include <utility>

namespace Fem {

    void VtkMeshDisplay::displayMesh(const MeshData& mesh_data) {
        if (!m_renderer) {
            std::cerr << "Error: No renderer set. Call setRenderer() first or use constructor with renderer." << std::endl;
            return;
        }

        // Remove existing mesh if any
        removeMesh();

        // Create VTK grid
        m_grid = createVtkGrid(mesh_data);

        // Setup rendering pipeline
        setupPipeline();

        // Reset camera for better view
        m_renderer->ResetCamera();

        // Adjust camera angle for better default view
        vtkSmartPointer<vtkCamera> camera = m_renderer->GetActiveCamera();
        camera->Azimuth(30);
        camera->Elevation(30);
    }

    void VtkMeshDisplay::setVisibility(bool visible) {
        if (m_mesh_actor) {
            m_mesh_actor->SetVisibility(visible);
        }
        if (m_edge_actor) {
            m_edge_actor->SetVisibility(visible);
        }
    }

    void VtkMeshDisplay::removeMesh() {
        if (m_mesh_actor) {
            m_renderer->RemoveActor(m_mesh_actor);
            m_mesh_actor = nullptr;
        }
        if (m_edge_actor) {
            m_renderer->RemoveActor(m_edge_actor);
            m_edge_actor = nullptr;
        }
        m_grid = nullptr;
    }

    vtkSmartPointer<vtkUnstructuredGrid> VtkMeshDisplay::createVtkGrid(const MeshData& mesh_data) {
        // Create points
        vtkSmartPointer<vtkPoints> points = vtkSmartPointer<vtkPoints>::New();
        points->SetNumberOfPoints(mesh_data.nodes.size());

        // Add nodes (VTK uses 0-based indexing, INP uses 1-based)
        std::map<int, vtkIdType> node_id_map;
        vtkIdType point_id = 0;

        for (const auto& node_pair : mesh_data.nodes) {
            const NodeData& node = node_pair.second;
            points->InsertPoint(point_id, node.x, node.y, node.z);
            node_id_map[node.id] = point_id++;
        }

        // Create unstructured grid
        vtkSmartPointer<vtkUnstructuredGrid> grid = vtkSmartPointer<vtkUnstructuredGrid>::New();
        grid->SetPoints(points);

        // Create cells for each element type separately
        std::map<int, ElementData>* element_map_ptr = nullptr;
        int vtk_cell_type = 0;

        // Process each element type
        auto processElements = [&grid, &node_id_map](std::map<int, ElementData>& elements, int vtk_type) {
            if (elements.empty()) return;

            vtkSmartPointer<vtkCellArray> cells = vtkSmartPointer<vtkCellArray>::New();

            for (const auto& elem_pair : elements) {
                const ElementData& elem = elem_pair.second;
                cells->InsertNextCell(elem.nodes.size());

                for (int node_id : elem.nodes) {
                    auto it = node_id_map.find(node_id);
                    if (it != node_id_map.end()) {
                        cells->InsertCellPoint(it->second);
                    }
                }
            }

            // Set cells for this type
            grid->SetCells(vtk_type, cells);
        };

        // Process all element types
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.tria3), VTK_TRIANGLE);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.tria6), VTK_QUADRATIC_TRIANGLE);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.quad4), VTK_QUAD);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.quad8), VTK_QUADRATIC_QUAD);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.tetra4), VTK_TETRA);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.tetra10), VTK_QUADRATIC_TETRA);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.hexa8), VTK_HEXAHEDRON);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.hexa20), VTK_QUADRATIC_HEXAHEDRON);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.penta6), VTK_WEDGE);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.penta15), VTK_QUADRATIC_WEDGE);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.seg2), VTK_LINE);
        processElements(const_cast<std::map<int, ElementData>&>(mesh_data.seg3), VTK_QUADRATIC_EDGE);

        return grid;
    }

    void VtkMeshDisplay::setupPipeline() {
        if (!m_grid || !m_renderer) {
            return;
        }

        // Create mapper
        vtkSmartPointer<vtkDataSetMapper> mapper = vtkSmartPointer<vtkDataSetMapper>::New();

        // Apply shrink filter if requested
        if (m_shrink_factor > 0.0) {
            vtkSmartPointer<vtkShrinkFilter> shrink_filter = vtkSmartPointer<vtkShrinkFilter>::New();
            shrink_filter->SetInputData(m_grid);
            shrink_filter->SetShrinkFactor(m_shrink_factor);
            mapper->SetInputConnection(shrink_filter->GetOutputPort());
        } else {
            mapper->SetInputData(m_grid);
        }

        mapper->ScalarVisibilityOff(); // Don't use scalar coloring

        // Create mesh actor
        m_mesh_actor = vtkSmartPointer<vtkActor>::New();
        m_mesh_actor->SetMapper(mapper);
        m_mesh_actor->GetProperty()->SetColor(m_mesh_color);
        m_mesh_actor->GetProperty()->SetBackfaceCulling(!m_show_backface);

        // Set representation
        if (m_wireframe) {
            m_mesh_actor->GetProperty()->SetRepresentationToWireframe();
        } else {
            m_mesh_actor->GetProperty()->SetRepresentationToSurface();
        }

        // Add mesh actor to renderer
        m_renderer->AddActor(m_mesh_actor);

        // Add edge display if requested
        if (m_show_edges) {
            vtkSmartPointer<vtkExtractEdges> edge_extractor = vtkSmartPointer<vtkExtractEdges>::New();
            edge_extractor->SetInputData(m_grid);

            vtkSmartPointer<vtkDataSetMapper> edge_mapper = vtkSmartPointer<vtkDataSetMapper>::New();
            edge_mapper->SetInputConnection(edge_extractor->GetOutputPort());
            edge_mapper->ScalarVisibilityOff();

            m_edge_actor = vtkSmartPointer<vtkActor>::New();
            m_edge_actor->SetMapper(edge_mapper);
            m_edge_actor->GetProperty()->SetColor(m_edge_color);
            m_edge_actor->GetProperty()->SetRepresentationToWireframe();
            m_edge_actor->GetProperty()->SetLineWidth(1.0);

            m_renderer->AddActor(m_edge_actor);
        }
    }

} // namespace Fem