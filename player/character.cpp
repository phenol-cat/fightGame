//
// Created by shenlehan233 on 25-10-24.
//

#include "character.h"

Character::Character(int id, const QString& name, const QColor& color, const Stats& stats)
    : id_(id), name_(name), color_(color), stats_(stats) {
}

// Get default character (character 0)
Character Character::getDefaultCharacter() {
    Stats defaultStats = {
        300.0,  // maxSpeed
        2400.0, // acceleration
        -500.0, // jumpVelocity
        300.0,  // friction
        1000.0, // gravity
        1000,   // maxHealth
        10,     // attackDamage
        60.0,   // attackWidth
        30.0,   // attackHeight
        0.3,    // attackDuration
        0.5     // attackCooldown
    };
    
    return Character(0, "Default Fighter", QColor(65, 105, 225), defaultStats); // Blue color
}

// Get character by ID
Character Character::getCharacterById(int id) {
    switch (id) {
        case 0:
            return getDefaultCharacter();
            
        case 1: {
            Stats stats = {
                350.0,  // maxSpeed (faster)
                2600.0, // acceleration
                -550.0, // jumpVelocity (higher jump)
                250.0,  // friction (less friction)
                1000.0, // gravity
                800,    // maxHealth (less health)
                15,     // attackDamage (higher damage)
                55.0,   // attackWidth
                35.0,   // attackHeight
                0.25,   // attackDuration (faster attack)
                0.4     // attackCooldown (shorter cooldown)
            };
            return Character(1, "Speedster", QColor(220, 20, 60), stats); // Red color
        }
        
        case 2: {
            Stats stats = {
                250.0,  // maxSpeed (slower)
                2000.0, // acceleration
                -450.0, // jumpVelocity
                350.0,  // friction
                1000.0, // gravity
                1500,   // maxHealth (more health)
                30,     // attackDamage (much higher damage)
                70.0,   // attackWidth (wider attack)
                40.0,   // attackHeight (taller attack)
                0.5,    // attackDuration (slower attack)
                0.8     // attackCooldown (longer cooldown)
            };
            return Character(2, "Tank", QColor(34, 139, 34), stats); // Green color
        }
        
        default:
            return getDefaultCharacter();
    }
}