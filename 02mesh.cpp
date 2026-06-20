#pragma once

#include "02main.h"

//namespace {
	class MeshLoader{
		/*フレンド関数・クラス*/
		/*なし*/
	public:
		/*公開変数*/
		/*なし*/

		/*公開関数*/
		MeshLoader();
		~MeshLoader();

		bool Load(const char *filePath, Mesh *&meshes, Material *&materilas);

	private:
		/*プライベート変数*/
		/*なし*/

		/*プライベート関数*/
		void ParseMesh(Mesh &destMest, const aiMesh *pSrcMesh);
		void ParseMaterial(Material &destMaterial, const aiMaterial *pSrcMaterial);
	};

	MeshLoader::MeshLoader()
	{
		/*なにもしない*/
	}

	MeshLoader::~MeshLoader()
	{
		/*なにもしない*/
	}

	/*ロード*/
	bool MeshLoader::Load(const char *filePath, Mesh *&meshes, Material *&materials)
	{
		NR(filePath);

		Assimp::Importer importer;
		int flag = 0;
		flag |= aiProcess_Triangulate;
		flag |= aiProcess_PreTransformVertices;
		flag |= aiProcess_CalcTangentSpace;
		flag |= aiProcess_GenSmoothNormals;
		flag |= aiProcess_GenUVCoords;
		flag |= aiProcess_RemoveRedundantMaterials;
		flag |= aiProcess_OptimizeMeshes;

		/*ファイルを読み込み*/
		auto pScene = importer.ReadFile(filePath, flag);
		NR(pScene);

		meshes = new Mesh[pScene->mNumMeshes]{};

		/*メッシュデータを変換*/
		for(size_t i = 0; i < pScene->mNumMeshes; i++){
			const auto pMesh = pScene->mMeshes[i];
			ParseMesh(meshes[i], pMesh);
		}

		materials = new Material[pScene->mNumMaterials]{};

		/*メッシュデータを変換*/
		for(size_t i = 0; i < pScene->mNumMaterials; i++){
			const auto pMaterial = pScene->mMaterials[i];
			ParseMaterial(materials[i], pMaterial);
		}

		pScene = nullptr;
		
		return true;
	}

	/*メッシュを解析*/
	void MeshLoader::ParseMesh(Mesh &destMesh, const aiMesh *pSrcMesh)
	{
		destMesh.materialID = pSrcMesh->mMaterialIndex;

		aiVector3D zero3D(0.0f, 0.0f, 0.0f);

		/*頂点データのメモリを確保*/
		destMesh.vertexes = new Vertex [pSrcMesh->mNumVertices]{};
		destMesh.uVertexesLen = pSrcMesh->mNumVertices;
		aiColor4D defColor = aiColor4D(1.0f, 1.0f, 0.0f, 0.5f);

		for(UINT i = 0; i < pSrcMesh->mNumVertices; i++){
			auto pPosition = &(pSrcMesh->mVertices[i]);
			auto pColor = &defColor;
			//if(pSrcMesh->mColors[0]){
			//	/*未検証のコード*/
			//	pColor = &(pSrcMesh->mColors[0][i]);
			//}
			auto pNormal = &(pSrcMesh->mNormals[i]);
			auto pTexCoord = (pSrcMesh->HasTextureCoords(0) ? &(pSrcMesh->mTextureCoords[0][i]) : &zero3D);
			auto pTangent = (pSrcMesh->HasTangentsAndBitangents() ? &(pSrcMesh->mTangents[i]) : &zero3D);

			/*
			DirectX::XMFLOAT3 position = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT4 color = {0.0f, 0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT2 textureCoodinate = {0.0f, 0.0f};
	DirectX::XMFLOAT3 normal = {0.0f, 0.0f, 0.0f};
	DirectX::XMFLOAT3 tangent = {0.0f, 0.0f, 0.0f};*/
			destMesh.vertexes[i] = Vertex(
				DirectX::XMFLOAT3(pPosition->x, pPosition->y, pPosition->z),
				DirectX::XMFLOAT4(pColor->r, pColor->g, pColor->b, pColor->a),
				DirectX::XMFLOAT2(pTexCoord->x, pTexCoord->y),
				DirectX::XMFLOAT3(pNormal->x, pNormal->y, pNormal->z),
				DirectX::XMFLOAT3(pTangent->x, pTangent->y, pTangent->z)
				);
		}

		destMesh.indexes = new UINT [pSrcMesh->mNumFaces * 3];
		destMesh.uIndexesLen = pSrcMesh->mNumFaces * 3;

		for(UINT i = 0; i < pSrcMesh->mNumFaces; i++){
			const auto &face = pSrcMesh->mFaces[i];
			NRV(face.mNumIndices == 3);

			destMesh.indexes[i * 3 + 0] = face.mIndices[0];
			destMesh.indexes[i * 3 + 1] = face.mIndices[1];
			destMesh.indexes[i * 3 + 2] = face.mIndices[2];
		}
	}

	/*マテリアルを解析*/
	void MeshLoader::ParseMaterial(Material &destMaterial, const aiMaterial *pSrcMaterial)
	{
		/*拡散反射成分*/
		{
			aiColor3D color(0.0f, 0.0f, 0.0f);

			if(pSrcMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS){
				destMaterial.diffuse.x = color.r;
				destMaterial.diffuse.y = color.g;
				destMaterial.diffuse.z = color.b;
			}else{
				destMaterial.diffuse.x = 0.5f;
				destMaterial.diffuse.x = 0.5f;
				destMaterial.diffuse.x = 0.5f;
			}
		}

		/*鏡面反射成分*/
		{
			aiColor3D color(0.0f, 0.0f, 0.0f);

			if(pSrcMaterial->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS){
				destMaterial.specular.x = color.r;
				destMaterial.specular.y = color.g;
				destMaterial.specular.z = color.b;
			}else{
				destMaterial.specular.x = 0.0f;
				destMaterial.specular.y = 0.0f;
				destMaterial.specular.z = 0.0f;
			}
		}

		/*鏡面反射強度*/
		{
			auto shininess = 0.0f;
			if(pSrcMaterial->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS){
				destMaterial.shininess = shininess;
			}else{
				destMaterial.shininess = 0.0f;
			}
		}

		/*ディフューズマップ*/
		{
			aiString path;
			if(pSrcMaterial->Get(AI_MATKEY_TEXTURE_DIFFUSE(0), path) == AI_SUCCESS){
				strcpy_s(destMaterial.diffuseMapFilePath, path.C_Str());
			}else{
				destMaterial.diffuseMapFilePath[0] = '\0';
			}
		}
	}

	bool LoadMesh(const char *filePath, Mesh *&meshes, Material *&materiales)
	{
		MeshLoader loader;
		NR(!meshes);
		NR(!materiales);
		return loader.Load(filePath, meshes, materiales);
	}

	const D3D12_INPUT_ELEMENT_DESC inputLayoutElements[] = {
		{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
		{"OCLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
		{"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
		{"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
		{"TANGENT", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
	};

	const D3D12_INPUT_LAYOUT_DESC inputLayout = {
		Vertex::inputLayoutElements,
		Vertex::inputElementCount,
	};

//};