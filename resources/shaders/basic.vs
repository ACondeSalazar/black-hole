#version 330 core

//on ne dessine qu'un seul quad, la sortie represente la position du pixel en gros

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal; 
out vec2 fragTexCoord;

void main(){
    fragTexCoord = vertexTexCoord;
    gl_Position = vec4(vertexPosition, 1.0f);
}