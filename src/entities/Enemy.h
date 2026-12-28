#pragma once

#include "../utils/Constants.h"
#include "../utils/Enums.h"
#include "Treasure.h"

class Enemy {

    private:

        Direction direction = Direction::Left;
        EnemyType enemyType = EnemyType::Mine;
        Treasure *treasure = nullptr;
        
        SQ15x16 speed = 0;
        SQ15x16 x = 0;
        SQ15x16 y = 0;
        SQ15x16 speed_Orig = 0;
        SQ15x16 y_Orig = 0;

        bool active = false;
        uint8_t imageIdx = 0;
        uint8_t pickupImageIdx = 0;
        
    public:

        Direction getDirection()                        { return this->direction; }
        EnemyType getEnemyType()                        { return this->enemyType; }
        Treasure *getTreasure()                         { return this->treasure; }
        SQ15x16 getSpeed()                              { return this->speed; }
        SQ15x16 getX()                                  { return this->x; }        
        SQ15x16 getY()                                  { return this->y; }        
        bool isActive()                                 { return this->active; }        
        uint8_t getImageIdx()                           { return this->imageIdx; }        

        void setDirection(Direction val)                { this->direction = val; }
        void setEnemyType(EnemyType val)                { this->enemyType = val; }
        void setTreasure(Treasure *val)                 { this->treasure = val; }
        void setSpeed(SQ15x16 val)                      { this->speed = val; this->speed_Orig = val; }
        void setX(SQ15x16 val)                          { this->x = val; }
        void setY(SQ15x16 val)                          { this->y = val; this->y_Orig = val; }
        void setActive(bool val)                        { this->active = val; }
        void setImageIdx(uint8_t val)                   { this->imageIdx = val; }

    public:

        void incX(SQ15x16 inc) {

            this->x = this->x + inc;

        }

        EnemyUpdate update() {

            if (this->imageIdx == 0) {

                switch (this->enemyType) {

                    case EnemyType::Plane:

                        switch (this->direction) {

                            case Direction::Left:
                                this->x = this->x - this->speed;
                                break;

                            case Direction::Right:
                                this->x = this->x + this->speed;
                                break;
                        
                            default:
                                break;

                        }

                        break;

                    case EnemyType::Plane_Decelerate:

                        this->speed = this->speed * 0.94;

                        switch (this->direction) {

                            case Direction::Left:
                                this->x = this->x - this->speed;
                                break;

                            case Direction::Right:
                                this->x = this->x + this->speed;
                                break;
                        
                            default:
                                break;

                        }

                        if (this->y < Constants::Landing_Y - 3) {

                            this->y = this->y * 1.01;
                        }
                        else if (this->y > Constants::Landing_Y + 3) {

                            this->y = this->y * 0.99;
                        }

                        if (this->speed <= Constants::DecSpeed) {

                            this->enemyType = EnemyType::Plane_SetHeight;

                        }

                        break;

                    case EnemyType::Plane_Accelerate:

                        if (this->speed < this->speed_Orig) {

                            this->speed = this->speed * 1.05;

                        }

                        switch (this->direction) {

                            case Direction::Left:
                                this->x = this->x - this->speed;
                                break;

                            case Direction::Right:
                                this->x = this->x + this->speed;
                                break;
                        
                            default:
                                break;

                        }

                        if (this->speed > 1) {
                                
                            if (this->y.getInteger() < this->y_Orig.getInteger()) {

                                this->y = this->y * 1.01;

                            }
                            else if (this->y.getInteger() > this->y_Orig.getInteger()) {

                                this->y = this->y * 0.99;

                            }

                        }


                        if (this->speed >= this->speed_Orig && this->y.getInteger() == this->y_Orig.getInteger()) {

                            this->enemyType = EnemyType::Plane;

                        }

                        break;

                    case EnemyType::Plane_SetHeight:
                        {
                            switch (this->direction) {

                                case Direction::Left:

                                    if (this->x < treasure->getX() - 8) {

                                        this->x = this->x + 0.5;

                                    }
                                    else if (this->x > treasure->getX() - 8) {

                                        this->x = this->x - 0.5;

                                    }

                                    break;

                                case Direction::Right:

                                    if (this->x < treasure->getX() - 2) {

                                        this->x = this->x + 0.5;

                                    }
                                    else if (this->x > treasure->getX() - 2) {

                                        this->x = this->x - 0.5;

                                    }

                                    break;

                                default:
                                    break;

                            }

                            if (this->y < Constants::Landing_Y - 1) {

                                this->y = this->y + 1;

                            }
                            else if (this->y > Constants::Landing_Y + 1) {

                                this->y = this->y - 1;

                            }

                            SQ15x16 xDiff = this->x - treasure->getX();
                            SQ15x16 yDiff = this->y - Constants::Landing_Y;

                            switch (this->direction) {

                                case Direction::Left:

                                    if (xDiff > -16.0 && xDiff < 0 && yDiff > -1.5 && yDiff < 1.5) {

                                        this->y = Constants::Landing_Y;
                                        this->pickupImageIdx = 0;
                                        this->enemyType = EnemyType::Plane_Pickup;

                                    }

                                    break;

                                case Direction::Right:

                                    if (xDiff > -8.0 && xDiff < 8.0 && yDiff > -1.5 && yDiff < 1.5) {

                                        this->y = Constants::Landing_Y;
                                        this->pickupImageIdx = 0;
                                        this->enemyType = EnemyType::Plane_Pickup;

                                    }

                                    break;

                                default:
                                    break;

                            }

                        }

                        break;
                

                    case EnemyType::Plane_Pickup:

                        this->pickupImageIdx++;

                        if (this->pickupImageIdx == 160) {
                            treasure->setActive(false);
                            return EnemyUpdate::Treasure_PickedUp;
                        }

                        if (this->pickupImageIdx == 223) {
                            this->enemyType = EnemyType::Plane_Accelerate;
                        }

                        break;

                    default:
                        break;
                    
                }

            }
            else {

                this->imageIdx++;

                if (this->imageIdx == 12) {

                    this->active = false;
                    this->imageIdx = 0;
                    return EnemyUpdate::Inactive;
                    
                }

            }

            return EnemyUpdate::Normal;

        }


        // The beam's picture, 0 to 8: out, held (flickering) and back in ..

        uint8_t getPickupImageIdx() {

            if (this->pickupImageIdx < 64)      return this->pickupImageIdx / 8;
            if (this->pickupImageIdx < 192)     return 7 + ((this->pickupImageIdx - 64) % 16 < 8 ? 1 : 0);

            const uint8_t idx = (256 - this->pickupImageIdx) / 8;
            return idx > 7 ? 7 : idx;

        }

        // How far the treasure has risen up the beam ..

        uint8_t getLift() {

            if (this->enemyType != EnemyType::Plane_Pickup || this->imageIdx != 0 || this->pickupImageIdx < 64) return 0;
            return (this->pickupImageIdx - 64) / 12;

        }

        bool isPlane() {

            return this->enemyType >= EnemyType::Plane_Start && this->enemyType <= EnemyType::Plane_End;

        }

        Rect getRect() {

            const int16_t x = this->getX().getInteger() + 1;
            const int16_t y = this->getY().getInteger() + 1;

            switch (this->enemyType) {

                case EnemyType::Mine:       return { x, y, 7, 7 };
                case EnemyType::Heart:      return { x, y, 5, 5 };
                case EnemyType::Zap:        return { x, y, 6, 10 };
                default:                    return { x, y, 19, 10 };

            }

        }

};
