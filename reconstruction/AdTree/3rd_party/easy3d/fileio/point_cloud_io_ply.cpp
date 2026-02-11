/*
*	Copyright (C) 2015 by Liangliang Nan (liangliang.nan@gmail.com)
*	https://3d.bk.tudelft.nl/liangliang/
*
*	This file is part of Easy3D. If it is useful in your research/work,
*   I would be grateful if you show your appreciation by citing it:
*   ------------------------------------------------------------------
*           Liangliang Nan.
*           Easy3D: a lightweight, easy-to-use, and efficient C++
*           library for processing and rendering 3D data. 2018.
*   ------------------------------------------------------------------
*
*	Easy3D is free software; you can redistribute it and/or modify
*	it under the terms of the GNU General Public License Version 3
*	as published by the Free Software Foundation.
*
*	Easy3D is distributed in the hope that it will be useful,
*	but WITHOUT ANY WARRANTY; without even the implied warranty of
*	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
*	GNU General Public License for more details.
*
*	You should have received a copy of the GNU General Public License
*	along with this program. If not, see <http://www.gnu.org/licenses/>.
*/


#include <easy3d/fileio/point_cloud_io.h>
#include <easy3d/fileio/ply_reader_writer.h>
#include <easy3d/core/point_cloud.h>

#include <iostream>


namespace easy3d {

    namespace io {

        namespace details {

            template <typename PropertyT>
            inline bool extract_named_property(std::vector<PropertyT>& properties, PropertyT& wanted, const std::string& name) {
                typename std::vector<PropertyT>::iterator it = properties.begin();
                for (; it != properties.end(); ++it) {
                    const PropertyT& prop = *it;
                    if (prop.name == name) {
                        wanted = prop;
                        properties.erase(it);
                        return true;
                    }
                }
                return false;
            }

            template <typename T, typename PropertyT>
            inline void add_vertex_properties(PointCloud* cloud, const std::vector<PropertyT>& properties) {
                for (const auto& p : properties) {
                    std::string name = p.name;
                    if (p.size() != cloud->n_vertices()) {
                        std::cerr << "vertex property size (" << p.size()
                                  << ") does not match number of vertices ("
                                  << cloud->n_vertices() << ")" << std::endl;
                        continue;
                    }
                    if (name.find("v:") == std::string::npos)
                        name = "v:" + name;
                    auto prop = cloud->vertex_property<T>(name);
                    prop.vector() = p;
                }
            }

        } // namespace details


        bool load_ply(const std::string& file_name, PointCloud* cloud) {
            if (!cloud) {
                std::cerr << "null point cloud pointer" << std::endl;
                return false;
            }

            std::vector<Element> elements;
            PlyReader reader;
            if (!reader.read(file_name, elements))
                return false;

            Vec3Property coordinates;

            for (std::size_t i = 0; i < elements.size(); ++i) {
                Element& e = elements[i];
                if (e.name == "vertex") {
                    if (details::extract_named_property(e.vec3_properties, coordinates, "point"))
                        continue;
                    else {
                        std::cerr << "vertex coordinates (x, y, z properties) do not exist" << std::endl;
                        return false;
                    }
                }
            }

            // Compute translation offset from the first point (same as XYZ loader)
            dvec3 translation(0, 0, 0);
            if (!coordinates.empty()) {
                const vec3& first = coordinates[0];
                translation = dvec3(first.x, first.y, first.z);
            }

            for (std::size_t i = 0; i < coordinates.size(); ++i) {
                const vec3& p = coordinates[i];
                cloud->add_vertex(vec3(
                    static_cast<float>(p.x - translation.x),
                    static_cast<float>(p.y - translation.y),
                    static_cast<float>(p.z - translation.z)
                ));
            }

            // Store translation offset
            auto prop = cloud->add_model_property<dvec3>("translation");
            prop[0] = translation;
            std::cout << "input point cloud translated by [" << -translation << "]" << std::endl;

            // Add remaining vertex properties
            for (std::size_t i = 0; i < elements.size(); ++i) {
                Element& e = elements[i];
                if (e.name == "vertex") {
                    details::add_vertex_properties<vec3>(cloud, e.vec3_properties);
                    details::add_vertex_properties<float>(cloud, e.float_properties);
                    details::add_vertex_properties<int>(cloud, e.int_properties);
                }
            }

            return cloud->n_vertices() > 0;
        }


        bool save_ply(const std::string& file_name, const PointCloud* cloud, bool binary) {
            if (!cloud) {
                std::cerr << "null point cloud pointer" << std::endl;
                return false;
            }

            // Collect vertex element
            Element vertex_element("vertex", cloud->n_vertices());

            // Collect vertex coordinates
            auto points = cloud->get_vertex_property<vec3>("v:point");
            Vec3Property coords("vertex", "point", points.vector());
            vertex_element.vec3_properties.push_back(coords);

            // Collect other vertex properties
            const auto& all_properties = cloud->vertex_properties();
            for (auto name : all_properties) {
                if (name == "v:point") continue; // already added

                // Try vec3
                auto vec3_prop = cloud->get_vertex_property<vec3>(name);
                if (vec3_prop) {
                    std::string prop_name = (name.substr(0, 2) == "v:") ? name.substr(2) : name;
                    Vec3Property p("vertex", prop_name, vec3_prop.vector());
                    vertex_element.vec3_properties.push_back(p);
                    continue;
                }

                // Try float
                auto float_prop = cloud->get_vertex_property<float>(name);
                if (float_prop) {
                    std::string prop_name = (name.substr(0, 2) == "v:") ? name.substr(2) : name;
                    FloatProperty p("vertex", prop_name, float_prop.vector());
                    vertex_element.float_properties.push_back(p);
                    continue;
                }

                // Try int
                auto int_prop = cloud->get_vertex_property<int>(name);
                if (int_prop) {
                    std::string prop_name = (name.substr(0, 2) == "v:") ? name.substr(2) : name;
                    IntProperty p("vertex", prop_name, int_prop.vector());
                    vertex_element.int_properties.push_back(p);
                    continue;
                }
            }

            std::vector<Element> elements;
            elements.push_back(vertex_element);

            PlyWriter writer;
            return writer.write(file_name, elements, "point cloud saved by Easy3D", binary);
        }

    } // namespace io

} // namespace easy3d
