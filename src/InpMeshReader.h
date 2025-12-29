// InpMeshReader.h
#ifndef INPMESHREADER_H
#define INPMESHREADER_H

#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>
#include <filesystem>

namespace Fem {

    struct NodeData {
        int id;
        double x, y, z;
    };

    struct ElementData {
        int id;
        int type; // 0-11 for different element types
        std::vector<int> nodes;
    };

    struct MeshData {
        std::map<int, NodeData> nodes;
        std::map<int, ElementData> tria3;
        std::map<int, ElementData> tria6;
        std::map<int, ElementData> quad4;
        std::map<int, ElementData> quad8;
        std::map<int, ElementData> tetra4;
        std::map<int, ElementData> tetra10;
        std::map<int, ElementData> hexa8;
        std::map<int, ElementData> hexa20;
        std::map<int, ElementData> penta6;
        std::map<int, ElementData> penta15;
        std::map<int, ElementData> seg2;
        std::map<int, ElementData> seg3;
    };

    enum ElementType {
        TRIA3 = 0,
        TRIA6 = 1,
        QUAD4 = 2,
        QUAD8 = 3,
        TETRA4 = 4,
        TETRA10 = 5,
        HEXA8 = 6,
        HEXA20 = 7,
        PENTA6 = 8,
        PENTA15 = 9,
        SEG2 = 10,
        SEG3 = 11
    };

    class InpMeshReader {
    public:
        InpMeshReader() = default;
        ~InpMeshReader() = default;

        // Main reading function
        MeshData readInpFile(const std::string& filename);

        // Error handling
        bool hasError() const { return m_error_occurred; }
        std::string getErrorMessage() const { return m_error_message; }

    private:
        // Helper functions
        std::string trim(const std::string& str);
        std::string toUpper(const std::string& str);
        std::vector<std::string> split(const std::string& str, char delimiter);
        std::map<int, ElementData>* getElementMap(ElementType type);

        // Node numbering conversion
        void convertNodeNumbering(MeshData& mesh_data);

        // Member variables
        bool m_error_occurred = false;
        std::string m_error_message;
    };

} // namespace Fem

#endif // INPMESHREADER_H
