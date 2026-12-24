cbuffer Frame : register(b0) { float time; float focus; float boot; float aspect; };
struct V { float4 pos:SV_POSITION; float2 uv:TEXCOORD0; };
V VS(uint id:SV_VertexID){ V o; float2 p=float2((id<<1)&2,id&2); o.uv=p; o.pos=float4(p*float2(2,-2)+float2(-1,1),0,1); return o; }
float4 PS(V i):SV_TARGET {
 float2 p=i.uv; float wave=sin(p.x*5+p.y*7+time*.45)*.045;
 float3 c=lerp(float3(.025,.075,.025),float3(.29,.49,.12),saturate(1-p.y+wave));
 float band=exp(-abs(p.y-.65-wave-p.x*.12)*18);
 c+=band*float3(.09,.17,.035);
 float glow=exp(-length((p-float2(.5,.45))*float2(aspect,1))*4);
 c+=glow*float3(.08,.13,.04);
 if(boot<1){float2 q=(p-.5)*float2(aspect,1);float ring=exp(-abs(length(q)-.13)*100);c=lerp(float3(.015,.025,.015),c,boot)+ring*float3(.35,.8,.13)*(1-boot);}
 return float4(c,1);
}