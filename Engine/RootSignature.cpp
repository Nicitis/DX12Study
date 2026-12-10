#include "pch.h"
#include "RootSignature.h"
#include "Engine.h"

void RootSignature::Init()
{
	CreateSamplerDesc();
	CreateRootSignature();
}

void RootSignature::CreateSamplerDesc()
{
	_samplerDesc = CD3DX12_STATIC_SAMPLER_DESC(0);
}

void RootSignature::CreateRootSignature()
{
	// Root Signature: CPU와 GPU 간의 계약서
	// CPU에서 GPU로 외주를 맡겨야 하지만, 둘의 저장 공간은 다름
	// Root Descriptor Table을 이용하여 테이블 방식으로 Root Signature를 구성
	CD3DX12_DESCRIPTOR_RANGE ranges[] =
	{
		// CBV / SRV 레지스터를 테이블로 묶어 Root Signature에 전달
		CD3DX12_DESCRIPTOR_RANGE(D3D12_DESCRIPTOR_RANGE_TYPE_CBV, CBV_REGISTER_COUNT, 0), // b0~b4
		CD3DX12_DESCRIPTOR_RANGE(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, SRV_REGISTER_COUNT, 0), // t0~t4
	};

	// Root Parameter: Root Signature의 구성 요소
	CD3DX12_ROOT_PARAMETER param[1];
	// 테이블 쓰기
	param[0].InitAsDescriptorTable(_countof(ranges), ranges);

	// shader register: N번으로 넣으면 B(N) 레지스터를 보는 식. 보통, b0, b0처럼 같은 레지스터를 참조하면 문제가 생김.
	// b0-0, b0-1과 같이 구분할 수도 있는데 굳이?
	// Visibility: 다른 쉐이더에서도 볼 수 있는 변수인가? 기본은 D3D12_SHADER_VISIBILITY_ALL(모두 볼 수 있음)

	//D3D12_ROOT_SIGNATURE_DESC sigDesc = CD3DX12_ROOT_SIGNATURE_DESC(2, param); // CBV 방식
	D3D12_ROOT_SIGNATURE_DESC sigDesc = CD3DX12_ROOT_SIGNATURE_DESC(_countof(param), param, 1, &_samplerDesc);
	sigDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT; // 입력 조립기 단계(IA)

	ComPtr<ID3DBlob> blobSignature;
	ComPtr<ID3DBlob> blobError;
	::D3D12SerializeRootSignature(&sigDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blobSignature, &blobError);
	DEVICE->CreateRootSignature(0, blobSignature->GetBufferPointer(), blobSignature->GetBufferSize(), IID_PPV_ARGS(&_signature));
}
