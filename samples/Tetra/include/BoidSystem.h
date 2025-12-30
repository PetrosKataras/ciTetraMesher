#pragma once

#include "cinder/Vector.h"
#include <vector>
#include <random>

using namespace ci;

// Individual boid data for each tetrahedron
struct Boid {
    vec3 position;
    vec3 velocity;
    vec3 acceleration;
    vec3 homePosition;

    Boid() : position(0), velocity(0), acceleration(0), homePosition(0) {}

    Boid(const vec3& home)
        : position(home)
        , velocity(0)
        , acceleration(0)
        , homePosition(home)
    {}
};

class BoidSystem {
public:
    BoidSystem() {
        // Initialize random number generator
        std::random_device rd;
        mRng = std::mt19937(rd());
    }

    void initialize(const std::vector<vec3>& homePositions) {
        mBoids.clear();
        mBoids.reserve(homePositions.size());

        std::uniform_real_distribution<float> velDist(-mInitialVelocityRange, mInitialVelocityRange);

        for (const auto& pos : homePositions) {
            Boid boid(pos);
            // Start with small random velocity
            if (mEnableInitialVelocity) {
                boid.velocity = vec3(velDist(mRng), velDist(mRng), velDist(mRng));
            }
            mBoids.push_back(boid);
        }
    }

    void update(float deltaTime) {
        if (!mEnabled) {
            // When disabled, gradually move boids back to home positions
            for (auto& boid : mBoids) {
                vec3 toHome = boid.homePosition - boid.position;
                boid.position += toHome * 0.05f; // Smooth transition
                boid.velocity *= 0.95f; // Dampen velocity
            }
            return;
        }

        // Calculate forces for each boid
        for (size_t i = 0; i < mBoids.size(); ++i) {
            vec3 separation = calculateSeparation(i);
            vec3 alignment = calculateAlignment(i);
            vec3 cohesion = calculateCohesion(i);
            vec3 homeAttraction = calculateHomeAttraction(i);

            // Weight the forces
            separation *= mSeparationWeight;
            alignment *= mAlignmentWeight;
            cohesion *= mCohesionWeight;
            homeAttraction *= mHomeAttractionWeight;

            // Apply forces
            mBoids[i].acceleration = separation + alignment + cohesion + homeAttraction;
        }

        // Update positions and velocities
        for (auto& boid : mBoids) {
            boid.velocity += boid.acceleration * deltaTime;

            // Limit speed
            float speed = glm::length(boid.velocity);
            if (speed > mMaxSpeed) {
                boid.velocity = glm::normalize(boid.velocity) * mMaxSpeed;
            }

            boid.position += boid.velocity * deltaTime;
            boid.acceleration = vec3(0); // Reset acceleration
        }
    }

    const std::vector<Boid>& getBoids() const { return mBoids; }
    std::vector<Boid>& getBoids() { return mBoids; }

    // Parameter accessors
    void setEnabled(bool enabled) { mEnabled = enabled; }
    bool isEnabled() const { return mEnabled; }

    void setSeparationRadius(float radius) { mSeparationRadius = radius; }
    float getSeparationRadius() const { return mSeparationRadius; }

    void setSeparationWeight(float weight) { mSeparationWeight = weight; }
    float getSeparationWeight() const { return mSeparationWeight; }

    void setAlignmentRadius(float radius) { mAlignmentRadius = radius; }
    float getAlignmentRadius() const { return mAlignmentRadius; }

    void setAlignmentWeight(float weight) { mAlignmentWeight = weight; }
    float getAlignmentWeight() const { return mAlignmentWeight; }

    void setCohesionRadius(float radius) { mCohesionRadius = radius; }
    float getCohesionRadius() const { return mCohesionRadius; }

    void setCohesionWeight(float weight) { mCohesionWeight = weight; }
    float getCohesionWeight() const { return mCohesionWeight; }

    void setHomeAttractionWeight(float weight) { mHomeAttractionWeight = weight; }
    float getHomeAttractionWeight() const { return mHomeAttractionWeight; }

    void setMaxSpeed(float speed) { mMaxSpeed = speed; }
    float getMaxSpeed() const { return mMaxSpeed; }

    void setMaxForce(float force) { mMaxForce = force; }
    float getMaxForce() const { return mMaxForce; }

private:
    vec3 calculateSeparation(size_t index) {
        vec3 steer(0);
        int count = 0;

        const Boid& boid = mBoids[index];

        for (size_t i = 0; i < mBoids.size(); ++i) {
            if (i == index) continue;

            float dist = glm::distance(boid.position, mBoids[i].position);
            if (dist > 0 && dist < mSeparationRadius) {
                // Calculate vector pointing away from neighbor
                vec3 diff = boid.position - mBoids[i].position;
                diff = glm::normalize(diff);
                diff /= dist; // Weight by distance (closer = stronger)
                steer += diff;
                count++;
            }
        }

        if (count > 0) {
            steer /= (float)count;
        }

        if (glm::length(steer) > 0) {
            steer = glm::normalize(steer) * mMaxSpeed;
            steer -= boid.velocity;
            steer = limitForce(steer);
        }

        return steer;
    }

    vec3 calculateAlignment(size_t index) {
        vec3 sum(0);
        int count = 0;

        const Boid& boid = mBoids[index];

        for (size_t i = 0; i < mBoids.size(); ++i) {
            if (i == index) continue;

            float dist = glm::distance(boid.position, mBoids[i].position);
            if (dist > 0 && dist < mAlignmentRadius) {
                sum += mBoids[i].velocity;
                count++;
            }
        }

        if (count > 0) {
            sum /= (float)count;
            sum = glm::normalize(sum) * mMaxSpeed;

            vec3 steer = sum - boid.velocity;
            steer = limitForce(steer);
            return steer;
        }

        return vec3(0);
    }

    vec3 calculateCohesion(size_t index) {
        vec3 sum(0);
        int count = 0;

        const Boid& boid = mBoids[index];

        for (size_t i = 0; i < mBoids.size(); ++i) {
            if (i == index) continue;

            float dist = glm::distance(boid.position, mBoids[i].position);
            if (dist > 0 && dist < mCohesionRadius) {
                sum += mBoids[i].position;
                count++;
            }
        }

        if (count > 0) {
            sum /= (float)count;
            return seek(index, sum);
        }

        return vec3(0);
    }

    vec3 calculateHomeAttraction(size_t index) {
        const Boid& boid = mBoids[index];
        return seek(index, boid.homePosition);
    }

    vec3 seek(size_t index, const vec3& target) {
        const Boid& boid = mBoids[index];
        vec3 desired = target - boid.position;

        float dist = glm::length(desired);
        if (dist > 0) {
            desired = glm::normalize(desired);

            // Arrive behavior: slow down when approaching target
            if (dist < 5.0f) {
                float m = glm::mix(0.0f, mMaxSpeed, dist / 5.0f);
                desired *= m;
            } else {
                desired *= mMaxSpeed;
            }

            vec3 steer = desired - boid.velocity;
            steer = limitForce(steer);
            return steer;
        }

        return vec3(0);
    }

    vec3 limitForce(const vec3& force) {
        float len = glm::length(force);
        if (len > mMaxForce) {
            return glm::normalize(force) * mMaxForce;
        }
        return force;
    }

private:
    std::vector<Boid> mBoids;
    std::mt19937 mRng;

    // Boid parameters
    bool mEnabled = false;
    bool mEnableInitialVelocity = true;
    float mInitialVelocityRange = 0.5f;

    float mSeparationRadius = 2.0f;
    float mSeparationWeight = 1.5f;

    float mAlignmentRadius = 5.0f;
    float mAlignmentWeight = 1.0f;

    float mCohesionRadius = 5.0f;
    float mCohesionWeight = 1.0f;

    float mHomeAttractionWeight = 0.5f;

    float mMaxSpeed = 5.0f;
    float mMaxForce = 0.1f;
};
