/* Copyright 2018-2019 eswai <@eswai>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

void shingeta_type(void);
void shingeta_clear(void);

void shingeta_mode(uint16_t, keyrecord_t *);

void shingeta_on(void);
void shingeta_off(void);
bool shingeta_state(void);

bool process_shingeta(uint16_t, keyrecord_t *);
void set_shingeta(uint8_t);

typedef enum shingeta_keycodes {
  SG_TOP = SAFE_RANGE,
  SG_M_TOP = SG_TOP,
  SG_1 = SG_TOP,
  SG_2,
  SG_3,
  SG_4,
  SG_5,
  SG_6,
  SG_7,
  SG_8,
  SG_9,
  SG_0,

  SG_Q,
  SG_W,
  SG_E,
  SG_R,
  SG_T,
  SG_Y,
  SG_U,
  SG_I,
  SG_O,
  SG_P,
  SG_BSLS,

  SG_A,
  SG_S,
  SG_D,
  SG_F,
  SG_G,
  SG_H,
  SG_J,
  SG_K,
  SG_L,
  SG_SCLN,

  SG_Z,
  SG_X,
  SG_C,
  SG_V,
  SG_B,
  SG_N,
  SG_M,
  SG_COMM,
  SG_DOT,
  SG_SLSH,

  SG_M_BOTTOM = SG_SLSH,
  SG_BOTTOM = SG_SLSH,
} SGKEYS;

#define SG_SAFE_RANGE (SG_BOTTOM+1)

enum shingeta_custom_keycodes {
  SG_TOGG = SG_SAFE_RANGE,
};
