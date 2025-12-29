// InpMeshReader.cpp
#include "InpMeshReader.h"
#include <cctype>
#include <stdexcept>

namespace Fem {

    MeshData InpMeshReader::readInpFile(const std::string& filename) {
        MeshData mesh_data;
        m_error_occurred = false;
        m_error_message.clear();

        std::ifstream main_file(filename);
        if (!main_file.is_open()) {
            m_error_occurred = true;
            m_error_message = "Cannot open file: " + filename;
            return mesh_data;
        }

        std::ifstream include_file;
        bool using_include = false;
        std::string line;

        bool model_definition = true;
        bool read_node = false;
        bool elm_2nd_line = false;

        ElementType current_element_type = TRIA3;
        int number_of_nodes = 0;
        std::map<int, ElementData>* current_element_map = nullptr;

        bool error_seg3 = false;
        bool error_not_supported_elemtype = false;
        std::string unsupported_elm_type;

        while (std::getline(main_file, line)) {
            // Skip empty lines
            if (trim(line).empty()) {
                continue;
            }

            // Process comments
            if (line.size() >= 2 && line[0] == '*' && line[1] == '*') {
                continue;
            }

            // Process INCLUDE directive
            if (toUpper(line.substr(0, 8)) == "*INCLUDE") {
                size_t pos = line.find('=');
                if (pos != std::string::npos) {
                    std::string include_path = trim(line.substr(pos + 1));
                    // Remove quotes
                    if (!include_path.empty() && (include_path.front() == '"' || include_path.front() == '\'')) {
                        include_path = include_path.substr(1);
                    }
                    if (!include_path.empty() && (include_path.back() == '"' || include_path.back() == '\'')) {
                        include_path = include_path.substr(0, include_path.size() - 1);
                    }

                    // Try to open include file
                    std::filesystem::path include_fs_path(include_path);
                    if (std::filesystem::exists(include_fs_path)) {
                        include_file.open(include_path);
                    } else {
                        // Try relative to main file
                        std::filesystem::path main_file_path(filename);
                        std::filesystem::path full_include_path = main_file_path.parent_path() / include_path;
                        include_file.open(full_include_path.string());
                    }

                    if (include_file.is_open()) {
                        using_include = true;
                        continue;
                    }
                }
            }

            // Read from include file if active
            std::ifstream& current_file = using_include ? include_file : main_file;

            // Check for keyword lines (starting with *)
            if (!line.empty() && line[0] == '*') {
                // Reset state
                read_node = false;
                current_element_map = nullptr;
                number_of_nodes = 0;
                elm_2nd_line = false;
                error_seg3 = false;
                error_not_supported_elemtype = false;

                // Process *NODE
                if (toUpper(line.substr(0, 5)) == "*NODE" && model_definition) {
                    read_node = true;
                    continue;
                }

                // Process *ELEMENT
                if (toUpper(line.substr(0, 8)) == "*ELEMENT") {
                    std::vector<std::string> parts = split(line.substr(8), ',');
                    std::string elm_type;

                    for (const auto& part : parts) {
                        std::string trimmed_part = trim(part);
                        if (toUpper(trimmed_part.substr(0, 4)) == "TYPE") {
                            size_t eq_pos = trimmed_part.find('=');
                            if (eq_pos != std::string::npos) {
                                elm_type = trim(trimmed_part.substr(eq_pos + 1));
                            }
                            break;
                        }
                    }

                    // Determine element type
                    std::string upper_elm_type = toUpper(elm_type);

                    if (upper_elm_type == "S3" || upper_elm_type == "CPS3" ||
                        upper_elm_type == "CPE3" || upper_elm_type == "CAX3") {
                        current_element_type = TRIA3;
                        number_of_nodes = 3;
                        current_element_map = &mesh_data.tria3;
                    }
                    else if (upper_elm_type == "S6" || upper_elm_type == "CPS6" ||
                             upper_elm_type == "CPE6" || upper_elm_type == "CAX6") {
                        current_element_type = TRIA6;
                        number_of_nodes = 6;
                        current_element_map = &mesh_data.tria6;
                    }
                    else if (upper_elm_type == "S4" || upper_elm_type == "S4R" ||
                             upper_elm_type == "CPS4" || upper_elm_type == "CPS4R" ||
                             upper_elm_type == "CPE4" || upper_elm_type == "CPE4R" ||
                             upper_elm_type == "CAX4" || upper_elm_type == "CAX4R") {
                        current_element_type = QUAD4;
                        number_of_nodes = 4;
                        current_element_map = &mesh_data.quad4;
                    }
                    else if (upper_elm_type == "S8" || upper_elm_type == "S8R" ||
                             upper_elm_type == "CPS8" || upper_elm_type == "CPS8R" ||
                             upper_elm_type == "CPE8" || upper_elm_type == "CPE8R" ||
                             upper_elm_type == "CAX8" || upper_elm_type == "CAX8R") {
                        current_element_type = QUAD8;
                        number_of_nodes = 8;
                        current_element_map = &mesh_data.quad8;
                    }
                    else if (upper_elm_type == "C3D4") {
                        current_element_type = TETRA4;
                        number_of_nodes = 4;
                        current_element_map = &mesh_data.tetra4;
                    }
                    else if (upper_elm_type == "C3D10") {
                        current_element_type = TETRA10;
                        number_of_nodes = 10;
                        current_element_map = &mesh_data.tetra10;
                    }
                    else if (upper_elm_type == "C3D8" || upper_elm_type == "C3D8R" ||
                             upper_elm_type == "C3D8I") {
                        current_element_type = HEXA8;
                        number_of_nodes = 8;
                        current_element_map = &mesh_data.hexa8;
                    }
                    else if (upper_elm_type == "C3D20" || upper_elm_type == "C3D20R" ||
                             upper_elm_type == "C3D20RI") {
                        current_element_type = HEXA20;
                        number_of_nodes = 20;
                        current_element_map = &mesh_data.hexa20;
                    }
                    else if (upper_elm_type == "C3D6") {
                        current_element_type = PENTA6;
                        number_of_nodes = 6;
                        current_element_map = &mesh_data.penta6;
                    }
                    else if (upper_elm_type == "C3D15") {
                        current_element_type = PENTA15;
                        number_of_nodes = 15;
                        current_element_map = &mesh_data.penta15;
                    }
                    else if (upper_elm_type == "B31" || upper_elm_type == "B31R" ||
                             upper_elm_type == "T3D2") {
                        current_element_type = SEG2;
                        number_of_nodes = 2;
                        current_element_map = &mesh_data.seg2;
                    }
                    else if (upper_elm_type == "B32" || upper_elm_type == "B32R" ||
                             upper_elm_type == "T3D3") {
                        current_element_type = SEG3;
                        number_of_nodes = 3;
                        current_element_map = &mesh_data.seg3;
                        error_seg3 = true;
                    }
                    else {
                        error_not_supported_elemtype = true;
                        unsupported_elm_type = upper_elm_type;
                    }

                    continue;
                }

                // Process *STEP
                if (toUpper(line.substr(0, 5)) == "*STEP") {
                    model_definition = false;
                    continue;
                }
            }

            // Read nodes
            if (read_node) {
                std::vector<std::string> parts = split(line, ',');
                if (parts.size() >= 4) {
                    try {
                        int number = std::stoi(trim(parts[0]));
                        double x = std::stod(trim(parts[1]));
                        double y = std::stod(trim(parts[2]));
                        double z = std::stod(trim(parts[3]));

                        mesh_data.nodes[number] = {number, x, y, z};
                    } catch (const std::exception& e) {
                        // Handle conversion errors
                        m_error_occurred = true;
                        m_error_message = "Error parsing node data: " + std::string(e.what());
                    }
                }
                continue;
            }

            // Read elements
            if (current_element_map != nullptr && number_of_nodes > 0) {
                std::vector<std::string> parts = split(line, ',');
                if (!parts.empty()) {
                    try {
                        ElementData elem;

                        if (!elm_2nd_line) {
                            elem.id = std::stoi(trim(parts[0]));
                            elem.type = static_cast<int>(current_element_type);

                            // Add node IDs from first line
                            for (size_t i = 1; i < parts.size() && elem.nodes.size() < static_cast<size_t>(number_of_nodes); ++i) {
                                elem.nodes.push_back(std::stoi(trim(parts[i])));
                            }

                            // Check if we need second line
                            if (elem.nodes.size() < static_cast<size_t>(number_of_nodes)) {
                                elm_2nd_line = true;
                                (*current_element_map)[elem.id] = elem;
                            } else {
                                (*current_element_map)[elem.id] = elem;
                                elm_2nd_line = false;
                            }
                        } else {
                            // Continue adding nodes from second line
                            int elem_id = (*current_element_map).rbegin()->first;
                            ElementData& elem = (*current_element_map)[elem_id];

                            for (size_t i = 0; i < parts.size() && elem.nodes.size() < static_cast<size_t>(number_of_nodes); ++i) {
                                elem.nodes.push_back(std::stoi(trim(parts[i])));
                            }

                            elm_2nd_line = false;
                        }
                    } catch (const std::exception& e) {
                        m_error_occurred = true;
                        m_error_message = "Error parsing element data: " + std::string(e.what());
                    }
                }
            }
        }

        // Print errors if any
        if (error_seg3) {
            std::cerr << "Error: seg3 (3-node beam element type) not supported, yet." << std::endl;
        } else if (error_not_supported_elemtype) {
            std::cerr << "Error: " << unsupported_elm_type << " not supported." << std::endl;
        }

        // Convert node numbering from CalculiX to FreeCAD format
        convertNodeNumbering(mesh_data);

        return mesh_data;
    }

    std::string InpMeshReader::trim(const std::string& str) {
        size_t start = str.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";

        size_t end = str.find_last_not_of(" \t\r\n");
        return str.substr(start, end - start + 1);
    }

    std::string InpMeshReader::toUpper(const std::string& str) {
        std::string result = str;
        std::transform(result.begin(), result.end(), result.begin(), ::toupper);
        return result;
    }

    std::vector<std::string> InpMeshReader::split(const std::string& str, char delimiter) {
        std::vector<std::string> tokens;
        std::stringstream ss(str);
        std::string token;

        while (std::getline(ss, token, delimiter)) {
            tokens.push_back(token);
        }

        return tokens;
    }

    std::map<int, ElementData>* InpMeshReader::getElementMap(ElementType type) {
        // This is not used in the current implementation but kept for future extensions
        return nullptr;
    }

    void InpMeshReader::convertNodeNumbering(MeshData& mesh_data) {
        // Convert tetra4 nodes from CalculiX to FreeCAD format
        for (auto& elem_pair : mesh_data.tetra4) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 4) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[1];
                elem.nodes[1] = temp[0];
                elem.nodes[2] = temp[2];
                elem.nodes[3] = temp[3];
            }
        }

        // Convert tetra10 nodes
        for (auto& elem_pair : mesh_data.tetra10) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 10) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[1];
                elem.nodes[1] = temp[0];
                elem.nodes[2] = temp[2];
                elem.nodes[3] = temp[3];
                elem.nodes[4] = temp[4];
                elem.nodes[5] = temp[6];
                elem.nodes[6] = temp[5];
                elem.nodes[7] = temp[8];
                elem.nodes[8] = temp[7];
                elem.nodes[9] = temp[9];
            }
        }

        // Convert hexa8 nodes
        for (auto& elem_pair : mesh_data.hexa8) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 8) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[5];
                elem.nodes[1] = temp[6];
                elem.nodes[2] = temp[7];
                elem.nodes[3] = temp[4];
                elem.nodes[4] = temp[1];
                elem.nodes[5] = temp[2];
                elem.nodes[6] = temp[3];
                elem.nodes[7] = temp[0];
            }
        }

        // Convert hexa20 nodes
        for (auto& elem_pair : mesh_data.hexa20) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 20) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[5];
                elem.nodes[1] = temp[6];
                elem.nodes[2] = temp[7];
                elem.nodes[3] = temp[4];
                elem.nodes[4] = temp[1];
                elem.nodes[5] = temp[2];
                elem.nodes[6] = temp[3];
                elem.nodes[7] = temp[0];
                elem.nodes[8] = temp[13];
                elem.nodes[9] = temp[14];
                elem.nodes[10] = temp[15];
                elem.nodes[11] = temp[12];
                elem.nodes[12] = temp[9];
                elem.nodes[13] = temp[10];
                elem.nodes[14] = temp[11];
                elem.nodes[15] = temp[8];
                elem.nodes[16] = temp[17];
                elem.nodes[17] = temp[18];
                elem.nodes[18] = temp[19];
                elem.nodes[19] = temp[16];
            }
        }

        // Convert penta6 nodes
        for (auto& elem_pair : mesh_data.penta6) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 6) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[4];
                elem.nodes[1] = temp[5];
                elem.nodes[2] = temp[3];
                elem.nodes[3] = temp[1];
                elem.nodes[4] = temp[2];
                elem.nodes[5] = temp[0];
            }
        }

        // Convert penta15 nodes
        for (auto& elem_pair : mesh_data.penta15) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 15) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[4];
                elem.nodes[1] = temp[5];
                elem.nodes[2] = temp[3];
                elem.nodes[3] = temp[1];
                elem.nodes[4] = temp[2];
                elem.nodes[5] = temp[0];
                elem.nodes[6] = temp[10];
                elem.nodes[7] = temp[11];
                elem.nodes[8] = temp[9];
                elem.nodes[9] = temp[7];
                elem.nodes[10] = temp[8];
                elem.nodes[11] = temp[6];
                elem.nodes[12] = temp[13];
                elem.nodes[13] = temp[14];
                elem.nodes[14] = temp[12];
            }
        }

        // Convert seg3 nodes
        for (auto& elem_pair : mesh_data.seg3) {
            ElementData& elem = elem_pair.second;
            if (elem.nodes.size() >= 3) {
                std::vector<int> temp = elem.nodes;
                elem.nodes[0] = temp[0];
                elem.nodes[1] = temp[2];
                elem.nodes[2] = temp[1];
            }
        }
    }

} // namespace Fem
