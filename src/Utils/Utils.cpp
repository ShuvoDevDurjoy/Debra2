#define STB_IMAGE_IMPLEMENTATION
#include "../../include/GraphEngine/Utils/Utils.hpp"
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static std::string readFileRecursive(const std::filesystem::path &path, std::set<std::string> &seen)
{
    const std::string absolute = std::filesystem::absolute(path).string();
    if (!seen.insert(absolute).second)
    {
        return "";
    }

    std::ifstream file(absolute);
    if (!file.is_open())
    {
        throw std::runtime_error("Failed to open shader file: " + absolute);
    }

    std::stringstream stream;
    stream << file.rdbuf();
    file.close();

    std::stringstream output;
    std::string line;
    while (std::getline(stream, line))
    {
        const std::string includeToken = "#include";
        const size_t includePos = line.find(includeToken);
        if (includePos == std::string::npos)
        {
            output << line << '\n';
            continue;
        }

        std::string remainder = line.substr(includePos + includeToken.size());
        const auto trim = [](std::string s) {
            size_t start = 0;
            while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
            size_t end = s.size();
            while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
            return s.substr(start, end - start);
        };
        remainder = trim(remainder);
        if (remainder.empty())
        {
            output << line << '\n';
            continue;
        }

        std::string includePath;
        if (remainder.front() == '"' || remainder.front() == '<')
        {
            const char closing = remainder.front() == '"' ? '"' : '>';
            const size_t closePos = remainder.find(closing, 1);
            if (closePos == std::string::npos)
            {
                output << line << '\n';
                continue;
            }
            includePath = remainder.substr(1, closePos - 1);
        }
        else
        {
            includePath = remainder;
        }

        if (includePath.empty())
        {
            output << line << '\n';
            continue;
        }

        const std::filesystem::path includeFullPath = std::filesystem::absolute(path.parent_path() / includePath);
        output << readFileRecursive(includeFullPath, seen) << '\n';
    }

    return output.str();
}

std::string readFile(std::string filename)
{
    std::set<std::string> seen;
    return readFileRecursive(std::filesystem::path(filename), seen);
}

void generateVertices(std::vector<float> &ver_arr, float r)
{
    // Center vertex (for triangle fan)
    ver_arr.push_back(0.0f); // x
    ver_arr.push_back(0.0f); // y
    ver_arr.push_back(0.0f); // z
    ver_arr.push_back(1.0f); // r (color)
    ver_arr.push_back(1.0f); // g (color)
    ver_arr.push_back(1.0f); // b (color)
    ver_arr.push_back(0.5f); // u (texture)
    ver_arr.push_back(0.5f); // v (texture)

    float angle = M_PI / 180.0f; // Convert degrees to radians
    float radius = r;

    for (int i = 0; i <= 360; ++i)
    {
        float x = radius * cos(i * angle);
        float y = radius * sin(i * angle);

        // Vertex position
        ver_arr.push_back(x);    // x
        ver_arr.push_back(y);    // y
        ver_arr.push_back(0.0f); // z

        // Color (you can set this to whatever color you want)
        ver_arr.push_back(1.0f); // r
        ver_arr.push_back(1.0f); // g
        ver_arr.push_back(1.0f); // b

        // Texture coordinates
        float u = (x / radius + 1.0f) / 2.0f; // Normalize x to [0, 1]
        float v = (y / radius + 1.0f) / 2.0f; // Normalize y to [0, 1]
        ver_arr.push_back(u);                 // u
        ver_arr.push_back(v);                 // v
    }
}
