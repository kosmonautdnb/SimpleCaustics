/*
  MIT License

  Copyright (c) 2026 Stefan Mader

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
*/
// The idea for this caustics algorithm came from Philipp Holzschneider, who told it to me around 2010
#include "GL.H"
#include <stdlib.h>
#include <stdio.h>
#include <conio.h>
#include <math.h>

#define XRES 640
#define YRES 480

#define CELLCOUNTX 64
#define CELLCOUNTY 64

#define GRIDWIDTH 125.f
#define GRIDHEIGHT 125.f
#define GRIDPOSX (-GRIDWIDTH/2.f)
#define GRIDPOSY 10
#define GRIDPOSZ (-GRIDHEIGHT/2.f)
#define WAVEHEIGHT 0.5
#define CAUSTICSPLANE -5

float vertexNormals[CELLCOUNTX*CELLCOUNTY*3];
float faceNormals[CELLCOUNTX*CELLCOUNTY*3];
float faceCausticsIntensity[CELLCOUNTX*CELLCOUNTY];
float vertexCausticsIntensity[CELLCOUNTX*CELLCOUNTY];
float causticsX[CELLCOUNTX*CELLCOUNTY];
float causticsZ[CELLCOUNTX*CELLCOUNTY];

float frand(float mn, float mx) {
  return (float)rand()/RAND_MAX*(mx-mn)+mn;
}

float wave(float x, float y, float t) {
  x *= 25;
  y *= 25;
  float v = 0;
  srand(0);
  for (int i = 0; i < 10; i++) {
    v += sin(x*frand(1,4)+y*frand(1,4)+t*frand(1,4));
  }
  v /= 10;
  return v * WAVEHEIGHT;
}

void normalColor(float nx, float ny, float nz) {
  float n = nx + ny;
  float s = 0;
  if (n+0.25 > 0) {
    s = pow(n-0.25,20.f);
    s *= 10;
  }
  float k = 0.5;
  glColor4f((n * 0.2 + s)*k, (n * 0.4 + s)*k, (n * 0.6 + s)*k, 1);
}

float area(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4) {
  float s1 = x1*y2+x2*y3+x3*y4+x4*y1;
  float s2 = y1*x2+y2*x3+y3*x4+y4*x1;
  return 0.5*fabs(s1-s2);
}


int main(int argc, const char *argv[]) {
  if (!glVesa(XRES,YRES,16)) {
    printf("Vesa init error.\n");
    exit(0);
  }

  glWatcomPrecisionTimer(GL_TRUE);
  glDisable(GL_CULL_FACE);
  glEnable(GL_DEPTH_TEST);

  while(!kbhit()) {

    float k = 0.5;
    glClearColor(0.2*k,0.4*k,0.6*k,1);
    glClear(GL_DEPTH_BUFFER_BIT|GL_COLOR_BUFFER_BIT);

    float t = glSeconds();

    float lightPosX = 0;
    float lightPosY = GRIDPOSY + sin(t)*1000+2000;
    float lightPosZ = 0;

    glMatrixMode(GL_PROJECTION); 
    glLoadIdentity(); 
    gluPerspective(90.0,16.0/9.0,0.1,100.0);
    
    glMatrixMode(GL_MODELVIEW); 
    glLoadIdentity(); 
    gluLookAt(0,0,0,0,0,-1,0,1,0);

    glBegin(GL_QUADS);
    {for (int y = 0; y < CELLCOUNTY; y++) {
      for (int x = 0; x < CELLCOUNTX; x++) {
        float xp[4],yp[4],zp[4];
        for (int y2 = 0; y2 <= 1; y2++) {
          for (int x2 = 0; x2 <= 1; x2++) {
            int p = x2 + y2 * 2;
            float xf = (float)(x + x2)/CELLCOUNTX;
            float yf = (float)(y + y2)/CELLCOUNTY;
            xp[p] = xf * GRIDWIDTH + GRIDPOSX;
            zp[p] = yf * GRIDHEIGHT + GRIDPOSZ;
            yp[p] = wave(xf,yf,t) + GRIDPOSY;
          }
        }
        double dx0 = xp[3]-xp[0];
        double dy0 = yp[3]-yp[0];
        double dz0 = zp[3]-zp[0];
        double dx1 = xp[2]-xp[1];
        double dy1 = yp[2]-yp[1];
        double dz1 = zp[2]-zp[1];
        double nx = dy1 * dz0 - dy0 * dz1;
        double ny = dz1 * dx0 - dz0 * dx1;
        double nz = dx1 * dy0 - dx0 * dy1;
        double l = sqrt(nx*nx+ny*ny+nz*nz);
        if (l != 0) l = 1 / l;
        nx *= l; ny *= l; nz *= l;
        faceNormals[(x+y*CELLCOUNTX)*3+0] = nx;
        faceNormals[(x+y*CELLCOUNTX)*3+1] = ny;
        faceNormals[(x+y*CELLCOUNTX)*3+2] = nz;
      }
    }}
    glEnd();

    {for (int y = 0; y < CELLCOUNTY; y++) {
      for (int x = 0; x < CELLCOUNTX; x++) {
        float vnx = 0;
        float vny = 0;
        float vnz = 0;
        for (int y2 = -1; y2 <= 0; y2++) {
          for (int x2 = -1; x2 <= 0; x2++) {
            int x3 = x + x2;
            int y3 = y + y2;
            if (x3 >= 0 && y3 >= 0) {
              vnx += faceNormals[(x3+y3*CELLCOUNTX)*3+0];
              vny += faceNormals[(x3+y3*CELLCOUNTX)*3+1];
              vnz += faceNormals[(x3+y3*CELLCOUNTX)*3+2];
            }
          }
        }
        double l = sqrt(vnx*vnx+vny*vny+vnz*vnz);
        if (l != 0) l = 1 / l;
        vnx *= l;
        vny *= l;
        vnz *= l;
        vertexNormals[(x+y*CELLCOUNTX)*3+0] = vnx;
        vertexNormals[(x+y*CELLCOUNTX)*3+1] = vny;
        vertexNormals[(x+y*CELLCOUNTX)*3+2] = vnz;
      }
    }}

    glBegin(GL_QUADS);
    {for (int y = 0; y < CELLCOUNTY-1; y++) {
      for (int x = 0; x < CELLCOUNTX-1; x++) {
        float xp[4],yp[4],zp[4],nx2[4],ny2[4],nz2[4];
        {for (int y2 = 0; y2 <= 1; y2++) {
          for (int x2 = 0; x2 <= 1; x2++) {
            int p = x2 + y2 * 2;
            float xf = (float)(x + x2)/CELLCOUNTX;
            float yf = (float)(y + y2)/CELLCOUNTY;
            xp[p] = xf * GRIDWIDTH + GRIDPOSX;
            zp[p] = yf * GRIDHEIGHT + GRIDPOSZ;
            yp[p] = wave(xf,yf,t) + GRIDPOSY;
            nx2[p] = vertexNormals[(x+x2+(y+y2)*CELLCOUNTX)*3+0];
            ny2[p] = vertexNormals[(x+x2+(y+y2)*CELLCOUNTX)*3+1];
            nz2[p] = vertexNormals[(x+x2+(y+y2)*CELLCOUNTX)*3+2];
          }
        }}

        normalColor(nx2[1],ny2[1],nz2[1]); glVertex3f(xp[1],yp[1],zp[1]);
        normalColor(nx2[0],ny2[0],nz2[0]); glVertex3f(xp[0],yp[0],zp[0]);
        normalColor(nx2[2],ny2[2],nz2[2]); glVertex3f(xp[2],yp[2],zp[2]);
        normalColor(nx2[3],ny2[3],nz2[3]); glVertex3f(xp[3],yp[3],zp[3]);

        {for (int y2 = 0; y2 <= 1; y2++) {
          for (int x2 = 0; x2 <= 1; x2++) {
            int p = x2 + y2 * 2;
            float incomingX = xp[p] - lightPosX;
            float incomingY = yp[p] - lightPosY;
            float incomingZ = zp[p] - lightPosZ;
            float il = sqrt(incomingX*incomingX+incomingY*incomingY+incomingZ*incomingZ);
            if (il != 0) il = 1/il;
            incomingX *= il; incomingY *= il; incomingZ *= il;
            float nx = vertexNormals[((x+x2)+(y+y2)*CELLCOUNTX)*3+0];
            float ny = vertexNormals[((x+x2)+(y+y2)*CELLCOUNTX)*3+1];
            float nz = vertexNormals[((x+x2)+(y+y2)*CELLCOUNTX)*3+2];
                  
            const double dot2NI = 2.0 * (nx*incomingX+ny*incomingY+nz*incomingZ);
            float reflX = incomingX-dot2NI*nx;
            float reflY = incomingY-dot2NI*ny;
            float reflZ = incomingZ-dot2NI*nz;
            xp[p] = xp[p] + reflX * (CAUSTICSPLANE-yp[p]) / reflY;
            zp[p] = zp[p] + reflZ * (CAUSTICSPLANE-yp[p]) / reflY;
            yp[p] = CAUSTICSPLANE;
          }
        }}
        float s = area(xp[1],zp[1],xp[0],zp[0],xp[2],zp[2],xp[3],zp[3]);
        float n = 1.f / (s+1) * 2;
        faceCausticsIntensity[x+y*CELLCOUNTX] = n;
        causticsX[x+y*CELLCOUNTX] = xp[0];
        causticsZ[x+y*CELLCOUNTX] = zp[0];
      }
    }}
    glEnd();

    {for (int y = 0; y < CELLCOUNTY-1; y++) {
      for (int x = 0; x < CELLCOUNTX-1; x++) {
        float c = 0;
        float w = 0;
        for (int y2 = -1; y2 <= 0; y2++) {
          for (int x2 = -1; x2 <= 0; x2++) {
            int x3 = x + x2;
            int y3 = y + y2;
            if (x3 >= 0 && y3 >= 0) {
              c += faceCausticsIntensity[x3+y3*CELLCOUNTX];
              w += 1;
            }
          }
        }
        if (w != 0) c /= w;
        vertexCausticsIntensity[x+y*CELLCOUNTX] = c;
      }
    }}


    glBegin(GL_QUADS);
    {for (int y = 0; y < CELLCOUNTY-2; y++) {
      for (int x = 0; x < CELLCOUNTX-2; x++) {

        float xp[4],yp[4],zp[4],n2[4];
        {for (int y2 = 0; y2 <= 1; y2++) {
          for (int x2 = 0; x2 <= 1; x2++) {
            int p = x2 + y2 * 2;
            xp[p] = causticsX[x+x2+(y+y2)*CELLCOUNTX];
            zp[p] = causticsZ[x+x2+(y+y2)*CELLCOUNTX];
            yp[p] = CAUSTICSPLANE;
            n2[p] = vertexCausticsIntensity[x+x2+(y+y2)*CELLCOUNTX];
          }
        }}
        float cr = 0.45;
        float cg = 0.375;
        float cb = 0.25;
        float e = -zp[0]*0.01;
        cr *= e;
        cg *= e;
        cb *= e;
        glColor4f(cr+n2[1]*0.2,cg+n2[1]*0.4,cb+n2[1]*0.6,1); glVertex3f(xp[1],yp[1],zp[1]);
        glColor4f(cr+n2[0]*0.2,cg+n2[0]*0.4,cb+n2[0]*0.6,1); glVertex3f(xp[0],yp[0],zp[0]);
        glColor4f(cr+n2[2]*0.2,cg+n2[2]*0.4,cb+n2[2]*0.6,1); glVertex3f(xp[2],yp[2],zp[2]);
        glColor4f(cr+n2[3]*0.2,cg+n2[3]*0.4,cb+n2[3]*0.6,1); glVertex3f(xp[3],yp[3],zp[3]);
      }
    }}
    glEnd();

    glRefreshMasked();
  }
  glDone();
  return 0;
}
