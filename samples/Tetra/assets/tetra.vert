#version 330
precision highp float;

in vec4 ciPosition;
in vec4 ciColor;
in vec3 ciNormal;

in vec3 centroidPosition;
in mat4 aModelMatrix;

uniform mat4 ciViewProjection;
uniform mat4 ciModelViewProjection;
uniform mat4 ciModelView;
uniform mat3 ciNormalMatrix;
uniform mat4 ciModelMatrix;

uniform float distance;
uniform vec4 boundingSphere;
uniform float tetraScaleFactor = 1.0;

out VertexData {
	vec4 position;
	vec3 normal;
	vec4 color;
	vec2 texCoord;
    int isVisible;
} vVertexOut;

void main() {
    // Apply boid transformation to centroid
    vec3 transformedCentroid = (aModelMatrix * vec4(centroidPosition, 1.0)).xyz;

    // Scale vertices around the (potentially transformed) centroid
    vec3 scaledPos = ( ciPosition.xyz - centroidPosition ) * tetraScaleFactor;

    // Apply boid transformation to the final position
    vec4 finalPosition = aModelMatrix * ( vec4( centroidPosition, 1.0 ) + vec4( scaledPos, 1.0 ) );
    gl_Position = ciModelViewProjection * finalPosition;

    vVertexOut.position = ciModelView * (aModelMatrix * ciPosition);
    vVertexOut.normal = ciNormalMatrix * ciNormal;
    vVertexOut.color = ciColor;

    // Use transformed centroid for visibility check
    vec3 distFromSphereCenter = transformedCentroid - boundingSphere.xyz;
    float distSquared = dot( distFromSphereCenter, distFromSphereCenter );
    vVertexOut.isVisible = distSquared > ( boundingSphere.w * boundingSphere.w ) ? 0 : 1;
}
