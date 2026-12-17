// A mild equidistant/radial lens mix. Keep the centre and all four corners
// registered to the original shot. Sample only inside the viewport.
float2 uv0=GetViewportUV(Parameters);
float2 p=uv0*2.-1.;
float2 unitAspect=float2(1.,.5625);
float r2=dot(p*unitAspect,p*unitAspect)/1.31640625;
float r=sqrt(max(1.e-6,r2));
float scale=lerp(1.,tan(.91*r)/(1.286369*r),LensMix);
float2 uv=.5+.5*p*min(scale,1.);
float2 invRes=View.ViewSizeAndInvSize.zw;
float2 center=ViewportUVToSceneTextureUV(uv,14);
float2 pixel=GetSceneTextureBufferSize(14).zw;
float2 fr=p*pixel*r2*Fringe;
float3 rgb=SceneTextureLookup(ClampSceneTextureUV(center,14),14,true).rgb;
float3 a=SceneTextureLookup(ClampSceneTextureUV(center+fr,14),14,true).rgb;
float3 b=SceneTextureLookup(ClampSceneTextureUV(center-fr,14),14,true).rgb;
rgb=float3(a.r,rgb.g,b.b);
float3 v=SceneTextureLookup(ClampSceneTextureUV(center+pixel*float2(.84,1.02),14),14,true).rgb+
         SceneTextureLookup(ClampSceneTextureUV(center-pixel*float2(.84,1.02),14),14,true).rgb;
float3 h=SceneTextureLookup(ClampSceneTextureUV(center+pixel*float2(-.84,1.02),14),14,true).rgb+
         SceneTextureLookup(ClampSceneTextureUV(center-pixel*float2(-.84,1.02),14),14,true).rgb;
float3 average=.25*(h+v);
float3 edge=clamp((rgb-average)*Detail,-.065,.065);
rgb=lerp(rgb+edge,average,.31*r2*r2);
float sensorLight=dot(rgb,float3(.2126,.7152,.0722));
float2 dotPos=floor(uv0/invRes)+float(View.StateFrameIndexMod8)*float2(37.,123.);
float noise=frac(52.982*frac(dot(dotPos,float2(.06711056,.00583715))))-.5;
float3 finalRGB=lerp(sensorLight.xxx,rgb,1.11);
finalRGB=(finalRGB-.39)*1.065+.4;
finalRGB*=float3(.973,1.002,1.023)*(1.-EdgeFalloff*r2*(.55+.45*r2));
finalRGB+=Sensor*noise*(1.3-saturate(sensorLight));
return saturate(lerp(FrameRGB.rgb,finalRGB,step(0.,LensMix)));
