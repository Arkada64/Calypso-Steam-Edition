/* Made by a tool of ours from handling_rows.json, driver/seats.json and dragula_rows.json: change the numbers there, never here.
 * The own numbers of the added cars, in the order of tm_newcars_list.h; newcar_rows() in tm_newcars.cpp, which includes this once, writes them into the program's tables.
 * O = the lender's number stays (it is copied while the game runs: no number of the game stands here). Feet, pounds, miles per hour, seconds. */
namespace newcar_numbers { constexpr float O = __builtin_nanf("");
constexpr TmNewCarRows ROWS[] = {
  { /* 925 Crazy 8, lender 914 */
    /* health, recharge, size of the people */ 150, 32, 0.74f,   /* size when ramming, turbo use, hack time */ 2, 1, 1,   /* explosion: size, strength, reach */
     { 5, 4, 13, 0, 0, 0, 0, 0 },
    /* mass, top speed, turbo x, pull | start, brake, grip, steering | jump, side, roll, height of the picture | springs, weight when ramming, smash, handbrake */
     { 3400, 138, 1.3f, 0.008f, 2.5f, O, O, 0.023f,
       O, O, O, 0, 140, 1.1f, 0.01f, 1.9f },
    /* wheels: x, y, z, radius (front left, rear left, front right, rear right); length of the springs */
     { -2.705f, 5.127f, -0.527f, 1.281f, -2.825f, -5.127f, -0.405f, 1.424f, 2.705f, 5.127f, -0.527f, 1.281f,
       2.825f, -5.127f, -0.405f, 1.424f, 0.8f, 0.8f, 0.8f, 0.8f, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* corners the car feels walls with */
     { -3.2f, 6.3f, 0, 0, -3.2f, -6.3f, 0, 0,
       3.2f, 6.3f, 0, 0, 3.2f, -6.3f, 0, 0 },
    /* views: what it looks at | where it stands; the first = the driver's eyes */
     { -0.98f, 1.5f, 1.96f, -1.28f, -0.9f, 2.16f, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O } },
  { /* 926 Yellow Jacket, lender 910 */
    /* health, recharge, size of the people */ 200, 32, 0.76f,   /* size when ramming, turbo use, hack time */ 3, 0.8f, 1.2f,   /* explosion: size, strength, reach */
     { 5, 4, 13, 0, 0, 0, 0, 0 },
    /* mass, top speed, turbo x, pull | start, brake, grip, steering | jump, side, roll, height of the picture | springs, weight when ramming, smash, handbrake */
     { 4500, 124, 1.3f, 0.0072f, 2.4f, O, O, 0.018f,
       O, O, O, 0, 140, 1.5f, 0.02f, 1.9f },
    /* wheels: x, y, z, radius (front left, rear left, front right, rear right); length of the springs */
     { -2.488f, 4.816f, -0.577f, 1.251f, -2.488f, -4.816f, -0.577f, 1.251f, 2.488f, 4.816f, -0.577f, 1.251f,
       2.488f, -4.816f, -0.577f, 1.251f, 0.8f, 0.8f, 0.8f, 0.8f, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* corners the car feels walls with */
     { -3, 6.5f, 0, 0, -3, -6.9f, 0, 0,
       3, 6.5f, 0, 0, 3, -6.9f, 0, 0 },
    /* views: what it looks at | where it stands; the first = the driver's eyes */
     { -1.05f, 3.24f, 1.87f, -1.35f, 0.84f, 2.07f, 0, 0, 2.4f, 0, -16.5f, 5,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O } },
  { /* 927 Twister, lender 901 */
    /* health, recharge, size of the people */ 160, 24, 0.57f,   /* size when ramming, turbo use, hack time */ 0, 1.1f, 0.6f,   /* explosion: size, strength, reach */
     { 4, 3, 12, 0, 0, 0, 0, 0 },
    /* mass, top speed, turbo x, pull | start, brake, grip, steering | jump, side, roll, height of the picture | springs, weight when ramming, smash, handbrake */
     { 1800, 165, 1.3f, 0.0085f, 2.8f, O, O, 0.028f,
       O, O, O, -0.2f, 180, 0.5f, 0, 2.2f },
    /* wheels: x, y, z, radius (front left, rear left, front right, rear right); length of the springs */
     { -2.688f, 4.707f, -0.304f, 1.004f, -3.057f, -4.707f, -0.067f, 1.191f, 2.688f, 4.707f, -0.304f, 1.004f,
       3.057f, -4.707f, -0.067f, 1.191f, 0.6f, 0.6f, 0.6f, 0.6f, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* corners the car feels walls with */
     { -2.9f, 6, 0, 0, -3.3f, -5.6f, 0, 0,
       2.9f, 6, 0, 0, 3.3f, -5.6f, 0, 0 },
    /* views: what it looks at | where it stands; the first = the driver's eyes */
     { 0, 2.14f, 0.89f, 0, -0.26f, 1.09f, 0, 0, 1.4f, 0, -15.5f, 3.7f,
       0, 0, 1.4f, 0, -23.5f, 5.4f, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O } },
  { /* 916 Dragula, lender 910 */
    /* health, recharge, size of the people */ 200, 32, 0.8f,   /* size when ramming, turbo use, hack time */ 3, 1, 1.2f,   /* explosion: size, strength, reach */
     { 5, 4, 14, 0, 0, 0, 0, 0 },
    /* mass, top speed, turbo x, pull | start, brake, grip, steering | jump, side, roll, height of the picture | springs, weight when ramming, smash, handbrake */
     { 5000, 140, 1.3f, 0.0074f, 2.4f, O, O, 0.019f,
       O, O, O, 0, 140, 1.5f, 0.02f, 1.9f },
    /* wheels: x, y, z, radius (front left, rear left, front right, rear right); length of the springs */
     { -3.103f, 7.775f, -1.626f, 1.295f, -3.155f, -7.775f, -1.088f, 1.834f, 3.103f, 7.775f, -1.626f, 1.295f,
       3.155f, -7.775f, -1.088f, 1.834f, 0.8f, 0.8f, 0.8f, 0.8f, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* corners the car feels walls with */
     { -3, 9, 0, 0, -3, -9, 0, 0,
       3, 9, 0, 0, 3, -9, 0, 0 },
    /* views: what it looks at | where it stands; the first = the driver's eyes */
     { -0.77f, -0.28f, 0.54f, -1.07f, -2.68f, 0.74f, 0, 0, 2.6f, 0, -23, 7,
       0, 0, 2.4f, 0, -33, 9.5f, 0, 2, 1, 0, -72, 22.8f,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O } },
  { /* 906 Mr. Slam, lender 910 */
    /* health, recharge, size of the people */ 240, 36, 0.8f,   /* size when ramming, turbo use, hack time */ 4, 0.8f, 1.3f,   /* explosion: size, strength, reach */
     { 5, 4, 14, 0, 0, 0, 0, 0 },
    /* mass, top speed, turbo x, pull | start, brake, grip, steering | jump, side, roll, height of the picture | springs, weight when ramming, smash, handbrake */
     { 6500, 112, 1.4f, 0.0045f, 2, O, O, 0.014f,
       70, O, O, 0, 140, 1.8f, 0.02f, 1.9f },
    /* wheels: x, y, z, radius (front left, rear left, front right, rear right); length of the springs */
     { -4.2f, 5.375f, -0.129f, 2.8f, -4.2f, -5.375f, -0.129f, 2.8f, 4.2f, 5.375f, -0.129f, 2.8f,
       4.2f, -5.375f, -0.129f, 2.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* corners the car feels walls with */
     { -3.2f, 12.4f, 0, 0, -3.2f, -8.7f, 0, 0,
       3.2f, 12.4f, 0, 0, 3.2f, -8.7f, 0, 0 },
    /* views: what it looks at | where it stands; the first = the driver's eyes */
     { -0.8f, 1.42f, 6.38f, -1.1f, -0.98f, 6.58f, 0, 0, 6, 0, -24, 13.5f,
       0, 0, 6, 0, -36, 15.5f, 0, 3, 1, 0, -78, 22.8f,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O } },
  { /* 928 Minion, lender 910 */
    /* health, recharge, size of the people */ 275, 36, 0.8f,   /* size when ramming, turbo use, hack time */ 4, 0.7f, 1.4f,   /* explosion: size, strength, reach */
     { 5, 4, 14, 0, 0, 0, 0, 0 },
    /* mass, top speed, turbo x, pull | start, brake, grip, steering | jump, side, roll, height of the picture | springs, weight when ramming, smash, handbrake */
     { 7000, 103, 1.3f, 0.0035f, 2, O, O, 0.0105f,
       70, O, O, 0, 140, 1.9f, 0.02f, 1.9f },
    /* wheels: x, y, z, radius (front left, rear left, front right, rear right); length of the springs */
     { -4.024f, 6.194f, -0.375f, 2.55f, -4.024f, -6.194f, -0.375f, 2.55f, 4.024f, 6.194f, -0.375f, 2.55f,
       4.024f, -6.194f, -0.375f, 2.55f, 0.8f, 0.8f, 0.8f, 0.8f, 0, 0, 0, 0,
       0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* corners the car feels walls with */
     { -3.4f, 10.6f, 0, 0, -3.4f, -9.3f, 0, 0,
       3.4f, 10.6f, 0, 0, 3.4f, -9.3f, 0, 0 },
    /* views: what it looks at | where it stands; the first = the driver's eyes */
     { -1.08f, 11, 2.6f, -1.08f, 7.9f, 2.8f, 0, 0, 5.2f, 0, -24, 12.5f,
       0, 0, 5.2f, 0, -36, 15, 0, 3, 1, 0, -78, 22.8f,
       O, O, O, O, O, O, O, O, O, O, O, O,
       O, O, O, O, O, O, O, O, O, O, O, O } }
}; }
