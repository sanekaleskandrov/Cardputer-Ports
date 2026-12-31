#include <math.h>
#include <stdint.h>
// Offline MDL viewmodel pass. Depth and UV share the same perspective denominator.
__declspec(dllexport) void draw(int n,int w,int h,int flip,float *verts,uint8_t *im,uint8_t *out,float *depth){
    for(int i=0;i<n;++i,verts+=15){
        float x[3],y[3],q[3];int skip=0;
        for(int j=0;j<3;j++){
            float *p=verts+5*j;
            if(p[0]<.6f){skip=1;break;}
            q[j]=1/p[0];x[j]=80+(flip?80:-80)*p[1]*q[j];y[j]=45-(flip?76:62)*p[2]*q[j];
        }
        if(skip)continue;
        float ax=x[1]-x[0],ay=y[1]-y[0],bx=x[2]-x[0],by=y[2]-y[0],det=ax*by-bx*ay;
        if(fabsf(det)<.001f)continue;
        int lo=fmaxf(0,fminf(x[0],fminf(x[1],x[2]))),hi=fminf(159,fmaxf(x[0],fmaxf(x[1],x[2])));
        int top=fmaxf(0,fminf(y[0],fminf(y[1],y[2]))),bot=fminf(89,fmaxf(y[0],fmaxf(y[1],y[2])));
        for(int b=top;b<=bot;b++)for(int a=lo;a<=hi;a++){
            float dx=a+.5f-x[0],dy=b+.5f-y[0],v=(dx*by-dy*bx)/det,r=(dy*ax-dx*ay)/det,u=1-v-r;
            if(u<0||v<0||r<0)continue;
            u*=q[0];v*=q[1];r*=q[2];float z=u+v+r;
            int k=b*160+a;if(z<=depth[k])continue;
            depth[k]=z;
            int s=(int)((u*verts[3]+v*verts[8]+r*verts[13])/z);
            int t=(int)((u*verts[4]+v*verts[9]+r*verts[14])/z);
            for(int c=0;c<3;c++)out[4*k+c]=im[3*(((t%h+h)%h)*w+(s%w+w)%w)+c];
            out[4*k+3]=255;
        }
    }
}
