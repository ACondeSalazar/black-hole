#version 330 core

in vec2 fragTexCoord;
in vec4 fragColor;

out vec4 finalColor;

uniform vec2 screenSize;
uniform vec3 cameraPosition;
uniform vec3 cameraTarget;

uniform int samples = 1;
uniform int maxSteps = 100;
uniform float hitPrecision = 0.001;

//black hole
uniform bool bhEnabled = true;
uniform float bhMass = 0.9e27;
uniform vec3 bhPos = vec3(0.0,4.0,0.0);

uniform float deformationBias = 0.1;

uniform float time = 0.0f;

const float c = 2.998e8;
const float G = 6.674e-11;

float rs = (2.0*G*bhMass) / (c*c);

mat3 getRotMat(vec3 axis, float angle){
    float s = sin(angle);
    float c = cos(angle);
    float oc = 1.0 - c;

    return mat3(
        oc*axis.x*axis.x + c,          oc*axis.x*axis.y - axis.z*s,  oc*axis.z*axis.x + axis.y*s,
        oc*axis.x*axis.y + axis.z*s,   oc*axis.y*axis.y + c,         oc*axis.y*axis.z - axis.x*s,
        oc*axis.z*axis.x - axis.y*s,   oc*axis.y*axis.z + axis.x*s,  oc*axis.z*axis.z + c
    );
}

float sdPlane(vec3 p) {return p.y;}

float sdSphere(vec3 p, float r){ return length(p) - r;}

float sdCircle(vec2 p, float r){ return length(p) - r;}

float sd3dCircle(vec3 p, float r, float h){
    mat3 rotmat = getRotMat(vec3(0.0,0.0,1.0), 0.2);
    
    vec3 newp = rotmat * p;

    float d = sdCircle(newp.xz, r);
    vec2 w = vec2(d, abs(newp.y) - h);
    float res = min(max(w.x, w.y), 0.0) + length(max(w, 0.0));
    return res;
}

float sdExtrudedCircle(vec3 p, float r1, float r2, float h){
    float res1 = sd3dCircle(p, r1, h);
    float res2 = sd3dCircle(p, r2, h * 2.0);
    return max(res1, -res2);
}

mat3 setCamera(vec3 ro, vec3 ta, float cr){
    vec3 cw = normalize(ta-ro);
    vec3 cp = vec3(sin(cr), cos(cr), 0.0);
    vec3 cu = normalize(cross(cw,cp));
    vec3 cv = normalize(cross(cu,cw));
    return mat3(cu,cv,cw);
}

//retourne 
vec2 opU(vec2 d1, vec2 d2){ return (d1.x < d2.x) ? d1 : d2;}

//return a pair (distance, ID object)
vec2 mapPosition(vec3 pos){

    vec2 res = vec2(1000000000000000000., 1.0);

    //res = opU(vec2(sdPlane(pos - vec3(0.0,-1000.0,0.0)), 2.0), vec2(sdSphere(pos, vec3(-20.0, 5.0, -20.0), 3.0), 1.0  ));

    res = opU(res, vec2(sdSphere(pos - bhPos, rs ), 3.0 ));

    //res = opU(res, vec2(sd3dCircle(pos, bhPos + vec3(0.,2,0.), 10, 0.1), 1.0));
    //res = opU(res, vec2(sd3dCircle(pos, bhPos + vec3(0.,-2.,0.), 5, 0.1), 1.0));

    res = opU(res, vec2(sdExtrudedCircle(pos - bhPos + vec3(0.,.4,0.), 40., rs*2,0.1), 1.0));
    //res = opU(res, vec2(sdExtrudedCircle(pos, bhPos + vec3(0.,.3,0.), 75., rs*10,.1), 1.0));

    return res;

}

vec3 computeNormal(in vec3 pos){

    vec3 eps = vec3(0.0005, 0.0, 0.0);
    vec3 nor = vec3(
        mapPosition(pos+eps.xyy).x - mapPosition(pos-eps.xyy).x,
        mapPosition(pos+eps.yxy).x - mapPosition(pos-eps.yxy).x,
        mapPosition(pos+eps.yyx).x - mapPosition(pos-eps.yyx).x);
    return normalize(nor);

}

/*
float computeSoftShadow(vec3 ro, vec3 rd, float tMin, float tMax){

    float res = 1.0;
    float t = tMin;
    for(int i = 0; i < 16; i++){
        float dist = mapPosition(ro + rd*t).x;
        res = min(res, 8.0 * h/T)
    }

}*/
//pour le sol
float checkers( in vec2 p )
{
    vec2 q = floor(p);
    return mod(q.x+q.y,2.);
}

float hash(float x){ return fract(sin(x)*152754.742);}
float hash(vec2 x){	return hash(x.x + hash(x.y));}

float value(vec2 p, float f) //value noise
{
    float bl = hash(floor(p*f + vec2(0.,0.)));
    float br = hash(floor(p*f + vec2(1.,0.)));
    float tl = hash(floor(p*f + vec2(0.,1.)));
    float tr = hash(floor(p*f + vec2(1.,1.)));
    
    vec2 fr = fract(p*f);    
    fr = (3. - 2.*fr)*fr*fr;	
    float b = mix(bl, br, fr.x);	
    float t = mix(tl, tr, fr.x);
    return  mix(b,t, fr.y);
}

vec3 background_color(vec3 rd){

    vec2 uv = rd.xy;
    
    if( abs(rd.x) > 0.5)
        uv.x = rd.z;
    else if( abs(rd.y) > 0.5)
        uv.y = rd.z;

        
    float brightness = value( uv*3., 25.); //(poor quality) "stars" created from value noise
    float color = value( uv*2., 20.); 
    brightness = pow(brightness, 128.);
  
    brightness = brightness*100.;
    brightness = clamp(brightness, 0., 1.);
    
    vec3 stars = brightness * mix(vec3(1., .6, .2), vec3(.2, .6, 1), color);

    //stars += vec3(0.1);

    return stars;

}

vec4 disk_color(vec3 pos){

    vec4 res = vec4(0.0);
    vec3 base_col = vec3(.8,.4,0);

    for(int i = 0; i < 6; i++){
        if(res.a >= 1.0) break;
        vec2 xy;
        float rot = mod((time * 3), 10000);

        xy.x = -pos.z*sin(rot) + pos.x*cos(rot);
        xy.y = pos.x*sin(rot) + pos.z*cos(rot);

        float x = abs(xy.x/(xy.y));
        float angle = 0.02 * atan(x);

        float u = length(pos) + time * 0.5; 

        float distBh = length(pos - bhPos);

        float height = 1.0/abs(pos.y - bhPos.y);

        float noise = 0.1 * value(vec2(angle,u*0.05), 30) / ((distBh*distBh*distBh)/20000);
        
        res += vec4(base_col,noise);

    }


    
    return res;

    //return bool(checkers(pos.xz/10.)) ? vec3(1.0,0.5,0.0) : vec3(0.2) ; 
}

//return object's diffuse color
vec4 mapDiffuse(float id, vec3 pos){

    switch(int(id)){
        case 1:
            return disk_color(pos);
        case 2:
            return bool(checkers(pos.xz)) ? vec4(0.5,0.5,0.5,1.0) : vec4(0.2) ; 
        default: return vec4(0.0);
    }

}

vec3 lightpos = vec3(10.0, 10.0, 0.0);

vec4 alphaBlend(vec4 dst, vec4 src) {
    vec3 rgb = dst.rgb * (1.0 - src.a) + src.rgb * src.a;
    float a   = dst.a + (1.0 - dst.a) * src.a;
    return vec4(rgb, a);
}



vec4 raymarch(inout vec3 ro, inout vec3 rd){

    float t = 0.0; //distance parcouru
    vec4 col = vec4(0.0);

    bool hit = false;

    for(int i = 0; i < maxSteps; i++){

        vec3 pos = ro + rd * t;

        float r = length(pos - bhPos);

        if(r - rs < 0){
            col = vec4(0.0,0.0,0.0,1.0);
            return col;
        }

        vec2 res = mapPosition(pos);

        float stepSize = clamp(res.x, 0.0001, 0.5);

        float n = 1.0 + deformationBias * rs /r;
        vec3 gradN = deformationBias * (-rs) * (pos - bhPos) / (r*r + 1e-6);

        vec3 perp = gradN - rd * dot(gradN, rd);


        if(bhEnabled){
            rd += (perp/n) * stepSize;
            rd = normalize(rd);

            pos += rd * stepSize;
        }

        if(res.x < hitPrecision){ //blinn phgong model
            vec4 diffuse = mapDiffuse(res.y, pos);
            col = alphaBlend(diffuse, col);

            hit = true;

            if(res.y == 3.0){ col = alphaBlend(col,vec4(0.0,0.0,0.0,1.0)); return col;}

            if(col.a >= 0.99) return col;
            break;
        }

        
        
        t += stepSize;//min(res.x,stepSize);//res.x;
        if (t >= 200) break;

    }


    if(!hit){
        vec4 bg = vec4(background_color(rd), 1.0);

        
    }

    if(col.a < 1.0){
        vec4 bg = vec4(background_color(rd), 1.0 - col.a);
        col = alphaBlend(bg, col);
    }

    return col;


}



void main() {

    vec4 pixelColor = vec4(0.0);

    //vec2 offset = vec2(float(m), float(n)) / float(samples) - 0.5;
    vec2 offset = vec2(0.0);
    vec2 pixelCoord = (-screenSize.xy + 2.0*(gl_FragCoord.xy+offset))/screenSize.y;
    vec3 ro = cameraPosition; //ray origin
    vec3 ta = cameraTarget;
    mat3 ca = setCamera(ro,ta,0.0); //camera to world transfo
    vec3 rd = ca * normalize(vec3(pixelCoord, 2.0)); //ray direction

    vec4 col = raymarch(ro,rd);

    pixelColor = alphaBlend(col,pixelColor);

    for(int m = 0; m < samples; m++){

        if (pixelColor.a < 1.0) {
            ro = ro + (rd*(m+1));
            vec4 next = raymarch(ro,rd);
            pixelColor = alphaBlend(next, pixelColor);
            //spixelColor = vec4(1);

        }
        
        
    }

    if (pixelColor.a < 1.0) {
            vec4 bg = vec4(background_color(rd),1. -pixelColor.a);
            //pixelColor = alphaBlend(bg, pixelColor);
            //pixelColor = vec4(1);

    }

    
    //(samples != 0) ? pixelColor /= float(samples) : pixelColor;
    
    finalColor = pixelColor;
}