struct VertexInput
{
	float3 position;
	float3 normal;
	float2 uv;
};

struct VertexOutput
{
	float4 position : SV_Position;
	float3 normal;
	float2 uv;
	float3 lightDirection;
	float3 viewDirection;
	uint32_t textureVariant;
};

struct UniformData
{
	float4x4 projection;
	float4x4 view;
	float4x4 model;
	float3 lightSource;
	uint32_t textureVariant;
};

Sampler2D Textures[];

[shader("vertex")]
VertexOutput main(VertexInput input, uniform UniformData* data)
{
	const float4 viewPosition = mul(mul(data->view, data->model), float4(input.position, 1.0));

	VertexOutput output;
	output.position = mul(data->projection, mul(data->view, mul(data->model, float4(input.position, 1.0))));
	output.normal = mul((float3x3)mul(data->view, data->model), input.normal);
	output.uv = input.uv;
	output.lightDirection = data->lightSource - viewPosition.xyz;
	output.viewDirection = -viewPosition.xyz;
	output.textureVariant = data->textureVariant;
	return output;
}

[shader("fragment")]
float4 main(VertexOutput input)
{
	const float3 n = normalize(input.normal);
	const float3 l = normalize(input.lightDirection);
	const float3 v = normalize(input.viewDirection);
	const float3 r = reflect(-l, n);
	const float3 d = max(dot(n, l), 0.0025);
	const float3 s = pow(max(dot(r, v), 0.0), 16.0) * 0.75;

	const float3 color = Textures[NonUniformResourceIndex(input.textureVariant)].Sample(input.uv).rgb;
	const float3 ambient = float3(0.1) * color;
	const float3 diffuse = max(dot(n, l), 0.0) * color;
	const float3 specular = pow(max(dot(r, v), 0.0), 16.0) * 0.75;

	return float4(ambient + diffuse + specular, 1.0);
}
