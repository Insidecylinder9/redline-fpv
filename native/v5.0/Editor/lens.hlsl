// RedLine FPV  /  CMOS optics at output resolution. Post-tonemap scene samples
// remain tied to the projected lens center. No head motion, temporal lag or crop.
float2 screen=GetViewportUV(Parameters);
float2 p=screen*2.-1.;
float2 aspect=float2(1.,View.ViewSizeAndInvSize.y/View.ViewSizeAndInvSize.x);
float r2=saturate(dot(p*aspect,p*aspect)/dot(aspect,aspect));
float r=sqrt(max(1e-7,r2));
float bend=tan(.91*r)/(1.286369*r);
float2 curved=.5+.5*p*min(1.,lerp(1.,bend,LensMix));
float2 uv=ViewportUVToSceneTextureUV(curved,14);
float2 dx=GetSceneTextureBufferSize(14).zw;
float2 offs=dx*p*Fringe*r2*(.71+.29*r2);
float3 axis=SceneTextureLookup(ClampSceneTextureUV(uv,14),14,true).rgb;
float3 img=float3(SceneTextureLookup(ClampSceneTextureUV(uv+offs,14),14,true).r,axis.g,
 SceneTextureLookup(ClampSceneTextureUV(uv-offs,14),14,true).b);
float2 a=dx*float2(.855,.98);
float2 b=dx*float2(-.985,.83);
float3 near4=.25*(SceneTextureLookup(ClampSceneTextureUV(uv+a,14),14,true).rgb+
 SceneTextureLookup(ClampSceneTextureUV(uv-a,14),14,true).rgb+
 SceneTextureLookup(ClampSceneTextureUV(uv+b,14),14,true).rgb+
 SceneTextureLookup(ClampSceneTextureUV(uv-b,14),14,true).rgb);
float3 luma=float3(.2126,.7152,.0722);
float l=dot(axis,luma);
float edge=dot(axis-near4,luma);
float amount=smoothstep(.025,.23,l)*(1.-smoothstep(.86,1.,l));
float detail=clamp(edge*Detail*amount,-.042,.036);
img=lerp(img+detail,near4,r2*r2*.062);
// Halo only around hot light sources. Prevent hard edges from acquiring outlines.
float3 spill=.25*(SceneTextureLookup(ClampSceneTextureUV(uv+a*3.7,14),14,true).rgb+
 SceneTextureLookup(ClampSceneTextureUV(uv-a*3.7,14),14,true).rgb+
 SceneTextureLookup(ClampSceneTextureUV(uv+b*3.7,14),14,true).rgb+
 SceneTextureLookup(ClampSceneTextureUV(uv-b*3.7,14),14,true).rgb);
img+=max(0.,spill-.63)*(.019+.027*r2)*(1.-saturate(img));
// Filmic knee, neutral whites, slightly cooler low exposures, lens falloff.
float high=smoothstep(.54,1.,l);
float3 rgb=lerp(l.xxx,img,.964-.125*high);
rgb+=(.044*(rgb-.43))*(1.-high);
rgb+=float3(.012,.019,.026)*pow(1.-saturate(l),2.);
rgb*=lerp(float3(.959,.992,1.016),float3(1.016,1.004,.981),smoothstep(.09,.8,l));
float lightness=max(0.,dot(rgb,luma));
float toe=saturate(lightness*9.)*(1.-smoothstep(.19,.56,lightness));
rgb+=float3(.018,.021,.024)*toe;
rgb*=1.-EdgeFalloff*r2*(.58+.42*r2);
float2 xy=floor(screen*View.ViewSizeAndInvSize.xy);
float2 shift=float(View.StateFrameIndexMod8)*float2(39.,153.);
float n1=frac(52.982*frac(dot(xy+shift,float2(.06711056,.00583715))));
float n2=frac(52.982*frac(dot((xy+shift).yx,float2(.031397,.027051))));
float n3=frac(52.982*frac(dot(floor(xy*.5)+shift,float2(.072153,.1382))));
float signal=saturate(dot(rgb,luma));
float grain=(n1+n2-1.)*.76+(n3-.5)*.42;
rgb+=Sensor*grain*(1.39-.98*signal)*(1.-.44*high);
return saturate(lerp(FrameRGB.rgb,rgb,step(0.,LensMix)));
