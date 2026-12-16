// Screen coordinates are in pixels. Keep all effects static while editing.
cbuffer Frame : register(b0) {
    row_major float4x4 vp;
    uint mode, extentX, extentY, strength;
};
Texture2D<float4> scene : register(t0);

float4 fullscreen(uint id:SV_VertexID) : SV_POSITION {
    return float4(id==1 ? 3.0 : -1.0, id==2 ? -3.0 : 1.0, 0, 1);
}
float4 sampleAt(int2 p) {
    return scene.Load(int3(clamp(p,int2(0,0),int2(extentX,extentY)-1),0));
}
float luma(float3 c) {return dot(c,float3(.299,.587,.114));}
float noise(float2 p) {return frac(52.982*frac(dot(p,float2(.06711,.0058388))));}
float bayer(int2 p) {
    int x=p.x&3,y=p.y&3;
    int lo=((x^y)&1)*2+(y&1);
    int hi=(((x^y)>>1)&1)*2+((y>>1)&1);
    return (4*lo+hi+.5)/16-.5;
}
float edges(int2 p,int stepSize) {
    float3 dx=sampleAt(p+int2(stepSize,0)).rgb-sampleAt(p-int2(stepSize,0)).rgb;
    float3 dy=sampleAt(p+int2(0,stepSize)).rgb-sampleAt(p-int2(0,stepSize)).rgb;
    return smoothstep(.065,.32,max(length(dx),length(dy)));
}
float3 graded(float level,float3 dark,float3 mid,float3 light) {
    return lerp(lerp(dark,mid,saturate(level*1.85)),light,saturate(level*2.17-1.17));
}
float3 shade(int2 p,float4 source,float2 uv) {
    float3 c=source.rgb;
    float y=luma(c);
    float grain=noise(p)-.5;
    float2 offset=uv-.5;
    float corner=saturate(2.0*dot(offset,offset));
    float surface=step(.01,source.a);
    float material=floor(source.a*5);
    float objectMask=step(2.5,material);
    float emission=step(3.5,material);
    float meshEdge=saturate((frac(source.a*5)-.05)/.90);
    float3 ivory=float3(.99,.946,.832);
    float3 ink=float3(.08,.067,.13);

    if(mode==1) { // Visible triangle edges from barycentrics, never a flat grid.
        float3 base=lerp(float3(.012,.032,.075),float3(.022,.10,.145),surface*y);
        float3 lineColor=lerp(float3(.14,.88,.94),float3(.94,1,.75),saturate(c.r-c.b+.32));
        return lerp(base,lineColor,meshEdge);
    }
    if(mode==2) {
        float2 fine=frac((p+.5)/19.0);
        float ruling=1.0-step(.0527,min(fine.x,fine.y));
        float3 paper=float3(.025,.12,.265)+float3(.018,.129,.219)*y;
        return lerp(paper+ruling*.064,float3(.80,.96,1),saturate(edges(p,1)*.95+meshEdge*.16));
    }
    if(mode==3) {
        float plaster=.48+.52*y-.21*edges(p,1)+.05*objectMask;
        return lerp(float3(.37,.43,.51)+.14*(1-uv.y),float3(1,.983,.938)*plaster,surface);
    }
    if(mode==4||mode==6) {
        int cell=max(2,(int)extentY/(mode==4?136:176));
        int2 q=p/cell;
        int2 center=q*cell+cell/2;
        float4 sampleBlock=sampleAt(center);
        float3 block=sampleBlock.rgb;
        float outline=edges(center,cell);
        float objectPixel=step(.60,sampleBlock.a);
        float litPixel=step(.80,sampleBlock.a);
        float d=bayer(q);
        if(mode==4) {
            if(sampleBlock.a==0)return float3(.068,.09,.175);
            float3 levels=float3(7,7,3);
            float3 boosted=lerp(luma(block).xxx,block,1.45);
            float3 limited=floor(saturate((boosted-.4)*1.12+.395)*levels+.5+d*.36)/levels;
            return lerp(limited,ink,.42*outline*objectPixel);
        }
        if(sampleBlock.a==0)return float3(.075,.165,.112);
        float value=luma(block)+.18*d+.09-.20*objectPixel-.29*outline+.51*litPixel;
        float t=floor(saturate(value)*3+.5);
        float3 lcd=t<.5?float3(.075,.165,.112):t<1.5?float3(.245,.397,.222):
                   t<2.5?float3(.55,.70,.29):float3(.83,.905,.505);
        return lcd;
    }
    if(mode==5) {
        float3 phosphor=float3(sampleAt(p+int2(1,0)).r,c.g,sampleAt(p-int2(1,0)).b);
        float3 stripes=(p.x%3)==0?float3(1,.85,.85):(p.x%3)==1?float3(.85,1,.85):float3(.85,.85,1);
        return saturate(phosphor*1.22)*stripes*((p.y%3)==0?.68:1.0)*(1-.48*corner);
    }
    if(mode==7) {
        float3 tone=lerp(float3(.06,1,.99),float3(1,.14,.60),smoothstep(-.12,.13,c.r-c.b));
        float glow=edges(p,1)*.78+edges(p,3)*.30+edges(p,6)*.16;
        return float3(.05,.015,.11)+float3(.15,.05,.25)*y+tone*glow;
    }
    if(mode==8) {
        float3 color=floor(saturate(lerp(y.xxx,c,1.5))*5+.5)/5;
        return lerp(color,ink,edges(p,1)*.94);
    }
    if(mode==9) {
        float h1=step(.82,frac((p.x+p.y)*.1667))*saturate((.78-y)*2.25);
        float h2=step(.86,frac((p.x-p.y)*.14286))*saturate((.54-y)*3);
        float graphite=saturate(.91*edges(p,1)+(h1+h2)*.53+.15*(1-y));
        return lerp(ivory+grain*.05,ink,graphite);
    }
    if(mode==10) {
        float2 tile=frac(float2(p.x+p.y,p.x-p.y)*.11)-.5;
        float dotRadius=saturate((1-y)*.53);
        float dots=1-smoothstep(dotRadius-.065,dotRadius+.065,length(tile));
        float3 printed=lerp(y.xxx,c,1.88)*1.16+float3(.06,.01,0);
        return lerp(printed,ink,saturate(dots*.64+edges(p,1)));
    }
    if(mode==11) {
        float3 soft=(c*4+sampleAt(p+int2(2,0)).rgb+sampleAt(p-int2(2,0)).rgb+
                     sampleAt(p+int2(0,2)).rgb+sampleAt(p-int2(0,2)).rgb)/8;
        return lerp(soft*float3(1.07,.96,1.04),float3(1,.895,.93),.34)+grain*.036;
    }
    if(mode==12) {
        float3 dusk=graded(saturate(y-.13*objectMask+.32*emission),float3(.084,.039,.22),float3(.90,.324,.175),float3(1,.942,.62));
        return lerp(dusk,c,.26)+float3(.19,.057,.018)*(1-uv.x)*(1-uv.y)-corner*.056-.13*objectMask*edges(p,1);
    }
    if(mode==13) {
        float3 moon=graded(y*y,float3(.025,.043,.135),float3(.144,.372,.65),float3(.74,1,1));
        return moon+float3(.023,.10,.18)*(1-uv.y)+.13*objectMask*edges(p,1)+emission*float3(.73,.57,.38);
    }
    if(mode==14)return saturate((y-.48)*1.55+.45+grain*.067-corner*.21).xxx;
    float3 antique=graded(y,float3(.14,.074,.047),float3(.72,.49,.30),ivory);
    return lerp(antique,ivory,.24*corner)+grain*.072;
}
float4 finish(float4 pos:SV_POSITION):SV_TARGET {
    int2 p=int2(pos.xy);
    float4 original=sampleAt(p);
    float3 paint=shade(p,original,pos.xy/float2(extentX,extentY));
    return float4(lerp(original.rgb,saturate(paint),strength*.01),1);
}
