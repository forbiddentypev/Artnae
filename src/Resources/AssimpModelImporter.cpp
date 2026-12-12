#include "AssimpModelImporter.hpp"

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <algorithm>
#include <cctype>
#include <limits>
#include <string>

namespace Artnae::Resources
{
    namespace
    {
        constexpr std::size_t MaximumModelElements = 16U * 1024U * 1024U;
    }

    ModelResourceHandle ImportAssimpModel(const BinaryResource& Binary, std::string& ErrorMessage)
    {
        if (Binary.Data.empty())
        {
            ErrorMessage = "Model file is empty.";
            return {};
        }
        const std::string Extension = Binary.Path.extension().string();
        std::string FormatHint = Extension;
        if (!FormatHint.empty() && FormatHint.front() == '.') FormatHint.erase(0, 1);
        std::transform(FormatHint.begin(), FormatHint.end(), FormatHint.begin(),
            [](unsigned char Character) { return static_cast<char>(std::tolower(Character)); });

        Assimp::Importer Importer;
        constexpr unsigned int Processing = aiProcess_Triangulate |
            aiProcess_JoinIdenticalVertices | aiProcess_PreTransformVertices |
            aiProcess_FlipUVs | aiProcess_ValidateDataStructure;
        const aiScene* Scene = Importer.ReadFileFromMemory(Binary.Data.data(), Binary.Data.size(),
            Processing, FormatHint.c_str());
        if (Scene == nullptr || Scene->mNumMeshes == 0 || Scene->mMeshes == nullptr)
        {
            const char* ImportError = Importer.GetErrorString();
            ErrorMessage = ImportError != nullptr && *ImportError != '\0'
                ? std::string("Model import failed: ") + ImportError
                : "Model contains no supported meshes.";
            return {};
        }

        auto Model = std::make_shared<ModelResource>();
        Model->Path = Binary.Path;
        for (unsigned int MeshNumber = 0; MeshNumber < Scene->mNumMeshes; ++MeshNumber)
        {
            const aiMesh* Mesh = Scene->mMeshes[MeshNumber];
            if (Mesh == nullptr || Mesh->mVertices == nullptr || Mesh->mNumVertices == 0 ||
                Mesh->mNumVertices > MaximumModelElements ||
                Model->Vertices.size() > MaximumModelElements - Mesh->mNumVertices ||
                Model->Vertices.size() + Mesh->mNumVertices > std::numeric_limits<std::uint32_t>::max())
            {
                ErrorMessage = "Imported model exceeds supported vertex limits or contains invalid mesh data.";
                return {};
            }

            const std::uint32_t VertexOffset = static_cast<std::uint32_t>(Model->Vertices.size());
            for (unsigned int VertexNumber = 0; VertexNumber < Mesh->mNumVertices; ++VertexNumber)
            {
                const aiVector3D& Position = Mesh->mVertices[VertexNumber];
                ModelVertex Vertex;
                Vertex.Position = {Position.x, Position.y, Position.z};
                if (Mesh->HasTextureCoords(0))
                {
                    const aiVector3D& Uv = Mesh->mTextureCoords[0][VertexNumber];
                    Vertex.TextureCoordinates = {Uv.x, Uv.y};
                }
                Model->Vertices.push_back(Vertex);
            }

            if (Mesh->mNumFaces > MaximumModelElements / 3U ||
                Model->Indices.size() > MaximumModelElements -
                    static_cast<std::size_t>(Mesh->mNumFaces) * 3U)
            {
                ErrorMessage = "Imported model exceeds supported index limits.";
                return {};
            }
            for (unsigned int FaceNumber = 0; FaceNumber < Mesh->mNumFaces; ++FaceNumber)
            {
                const aiFace& Face = Mesh->mFaces[FaceNumber];
                if (Face.mNumIndices != 3 || Face.mIndices == nullptr)
                {
                    ErrorMessage = "Model importer returned a face that was not triangulated.";
                    return {};
                }
                for (unsigned int Corner = 0; Corner < 3; ++Corner)
                {
                    if (Face.mIndices[Corner] >= Mesh->mNumVertices)
                    {
                        ErrorMessage = "Model importer returned an out-of-range mesh index.";
                        return {};
                    }
                    Model->Indices.push_back(VertexOffset + Face.mIndices[Corner]);
                }
            }
        }
        if (Model->Vertices.empty() || Model->Indices.empty())
        {
            ErrorMessage = "Model contains no supported indexed triangles.";
            return {};
        }
        return Model;
    }
}
