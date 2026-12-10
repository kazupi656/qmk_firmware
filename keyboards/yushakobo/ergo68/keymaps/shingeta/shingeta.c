/*
 * shingeta state machine with bitmask combination
 * Based on clean simultaneous-press architecture
 */

#include QMK_KEYBOARD_H
#include "shingeta.h"
#include <timer.h>

#if !defined(__AVR__)
  #include <string.h>
  #define memcpy_P(des, src, len) memcpy(des, src, len)
#endif

static bool is_shingeta = false;
static uint8_t shingeta_layer = 0;
static uint8_t n_modifier = 0;
static uint64_t keycomb = (uint64_t)0; // 同時押し状態を保持するビットマスク

#define TIMEOUT_THRESHOLD (60)
static uint16_t first_key_time = 0;

#define NGBUFFER 5
static uint16_t ninputs[NGBUFFER];
static uint8_t ng_chrcount = 0;

// キーコードを64bitの各ビットに割り当てるための定義
#define B_Q    ((uint64_t)1<<0)
#define B_W    ((uint64_t)1<<1)
#define B_E    ((uint64_t)1<<2)
#define B_R    ((uint64_t)1<<3)
#define B_T    ((uint64_t)1<<4)
#define B_Y    ((uint64_t)1<<5)
#define B_U    ((uint64_t)1<<6)
#define B_I    ((uint64_t)1<<7)
#define B_O    ((uint64_t)1<<8)
#define B_P    ((uint64_t)1<<9)

#define B_A    ((uint64_t)1<<10)
#define B_S    ((uint64_t)1<<11)
#define B_D    ((uint64_t)1<<12)
#define B_F    ((uint64_t)1<<13)
#define B_G    ((uint64_t)1<<14)
#define B_H    ((uint64_t)1<<15)
#define B_J    ((uint64_t)1<<16)
#define B_K    ((uint64_t)1<<17)
#define B_L    ((uint64_t)1<<18)
#define B_SCLN ((uint64_t)1<<19)

#define B_Z    ((uint64_t)1<<20)
#define B_X    ((uint64_t)1<<21)
#define B_C    ((uint64_t)1<<22)
#define B_V    ((uint64_t)1<<23)
#define B_B    ((uint64_t)1<<24)
#define B_N    ((uint64_t)1<<25)
#define B_M    ((uint64_t)1<<26)
#define B_COMM ((uint64_t)1<<27)
#define B_DOT  ((uint64_t)1<<28)
#define B_SLSH ((uint64_t)1<<29)

#define B_1    ((uint64_t)1<<30)
#define B_2    ((uint64_t)1<<31)
#define B_3    ((uint64_t)1<<32)
#define B_4    ((uint64_t)1<<33)
#define B_5    ((uint64_t)1<<34)
#define B_BSLS ((uint64_t)1<<35)

// キーコードからビット位置へ変換するヘルパー関数
uint64_t get_key_bit(uint16_t keycode) {
    switch (keycode) {
        case SG_1: return B_1;
        case SG_2: return B_2;
        case SG_3: return B_3;
        case SG_4: return B_4;
        case SG_5: return B_5;

        case SG_Q: return B_Q;
        case SG_W: return B_W;
        case SG_E: return B_E;
        case SG_R: return B_R;
        case SG_T: return B_T;
        case SG_Y: return B_Y;
        case SG_U: return B_U;
        case SG_I: return B_I;
        case SG_O: return B_O;
        case SG_P: return B_P;
        case SG_BSLS: return B_BSLS;

        case SG_A: return B_A;
        case SG_S: return B_S;
        case SG_D: return B_D;
        case SG_F: return B_F;
        case SG_G: return B_G;
        case SG_H: return B_H;
        case SG_J: return B_J;
        case SG_K: return B_K;
        case SG_L: return B_L;
        case SG_SCLN: return B_SCLN;

        case SG_Z: return B_Z;
        case SG_X: return B_X;
        case SG_C: return B_C;
        case SG_V: return B_V;
        case SG_B: return B_B;
        case SG_N: return B_N;
        case SG_M: return B_M;
        case SG_COMM: return B_COMM;
        case SG_DOT: return B_DOT;
        case SG_SLSH: return B_SLSH;
    }
    return 0;
}

typedef struct {
  uint64_t key;
  char kana[5];
} shingeta_keymap;

// かな変換テーブル（単独 および 親指同時押し）
const PROGMEM shingeta_keymap nicmap[] = {
  // --- 単独打鍵 ---
  {.key = B_1, .kana = "1"},
  {.key = B_2, .kana = "2"},
  {.key = B_3, .kana = "3"},
  {.key = B_4, .kana = "4"},
  {.key = B_5, .kana = "5"},
  {.key = B_Q, .kana = "-"},
  {.key = B_W, .kana = "ni"},
  {.key = B_E, .kana = "ha"},
  {.key = B_R, .kana = ","},
  {.key = B_T, .kana = "ti"},
  {.key = B_Y, .kana = "gu"},
  {.key = B_U, .kana = "ba"},
  {.key = B_I, .kana = "ko"},
  {.key = B_O, .kana = "ga"},
  {.key = B_P, .kana = "hi"},
  {.key = B_BSLS, .kana = "ge"},

  {.key = B_A, .kana = "no"},
  {.key = B_S, .kana = "to"},
  {.key = B_D, .kana = "ka"},
  {.key = B_F, .kana = "nn"},
  {.key = B_G, .kana = "xtu"},
  {.key = B_H, .kana = "ku"},
  {.key = B_J, .kana = "u"},
  {.key = B_K, .kana = "i"},
  {.key = B_L, .kana = "si"},
  {.key = B_SCLN, .kana = "na"},

  {.key = B_Z, .kana = "su"},
  {.key = B_X, .kana = "ma"},
  {.key = B_C, .kana = "ki"},
  {.key = B_V, .kana = "ru"},
  {.key = B_B, .kana = "tu"},
  {.key = B_N, .kana = "te"},
  {.key = B_M, .kana = "ta"},
  {.key = B_COMM, .kana = "de"},
  {.key = B_DOT, .kana = "."},
  {.key = B_SLSH, .kana = "bu"},

  // --- KC_K シフト (O = KC_K) ---
  {.key = B_K|B_1, .kana = "xa"},
  {.key = B_K|B_2, .kana = "xi"},
  {.key = B_K|B_3, .kana = "xu"},
  {.key = B_K|B_4, .kana = "xe"},
  {.key = B_K|B_5, .kana = "xo"},
  {.key = B_K|B_Q, .kana = "fa"},
  {.key = B_K|B_W, .kana = "go"},
  {.key = B_K|B_E, .kana = "hu"},
  {.key = B_K|B_R, .kana = "fi"},
  {.key = B_K|B_T, .kana = "fe"},
  {.key = B_K|B_A, .kana = "ho"},
  {.key = B_K|B_S, .kana = "ji"},
  {.key = B_K|B_D, .kana = "re"},
  {.key = B_K|B_F, .kana = "mo"},
  {.key = B_K|B_G, .kana = "yu"},
  {.key = B_K|B_Z, .kana = "du"},
  {.key = B_K|B_X, .kana = "zo"},
  {.key = B_K|B_C, .kana = "bo"},
  {.key = B_K|B_V, .kana = "mu"},
  {.key = B_K|B_B, .kana = "fo"},

  // --- KC_L シフト (O = KC_L) ---
  {.key = B_L|B_1, .kana = "xya"},
  {.key = B_L|B_2, .kana = "mya"},
  {.key = B_L|B_3, .kana = "myu"},
  {.key = B_L|B_4, .kana = "myo"},
  {.key = B_L|B_5, .kana = "xwa"},
  {.key = B_L|B_Q, .kana = "di"},
  {.key = B_L|B_W, .kana = "me"},
  {.key = B_L|B_E, .kana = "ke"},
  {.key = B_L|B_R, .kana = "thi"},
  {.key = B_L|B_T, .kana = "dhi"},
  {.key = B_L|B_A, .kana = "wo"},
  {.key = B_L|B_S, .kana = "sa"},
  {.key = B_L|B_D, .kana = "o"},
  {.key = B_L|B_F, .kana = "ri"},
  {.key = B_L|B_G, .kana = "zu"},
  {.key = B_L|B_Z, .kana = "ze"},
  {.key = B_L|B_X, .kana = "za"},
  {.key = B_L|B_C, .kana = "gi"},
  {.key = B_L|B_V, .kana = "ro"},
  {.key = B_L|B_B, .kana = "nu"},

  // --- KC_D シフト (O = KC_D) ---
  {.key = B_D|B_Y, .kana = "wi"},
  {.key = B_D|B_U, .kana = "pa"},
  {.key = B_D|B_I, .kana = "yo"},
  {.key = B_D|B_O, .kana = "mi"},
  {.key = B_D|B_P, .kana = "we"},
  {.key = B_D|B_BSLS, .kana = "who"},
  {.key = B_D|B_H, .kana = "he"},
  {.key = B_D|B_J, .kana = "a"},
  {.key = B_D|B_SCLN, .kana = "e"},
  {.key = B_D|B_N, .kana = "se"},
  {.key = B_D|B_M, .kana = "ne"},
  {.key = B_D|B_COMM, .kana = "be"},
  {.key = B_D|B_DOT, .kana = "pu"},
  {.key = B_D|B_SLSH, .kana = "vu"},

  // --- KC_S シフト (O = KC_S) ---
  {.key = B_S|B_Y, .kana = "she"},
  {.key = B_S|B_U, .kana = "pe"},
  {.key = B_S|B_I, .kana = "do"},
  {.key = B_S|B_O, .kana = "ya"},
  {.key = B_S|B_P, .kana = "je"},
  {.key = B_S|B_H, .kana = "bi"},
  {.key = B_S|B_J, .kana = "ra"},
  {.key = B_S|B_SCLN, .kana = "so"},
  {.key = B_S|B_N, .kana = "wa"},
  {.key = B_S|B_M, .kana = "da"},
  {.key = B_S|B_COMM, .kana = "pi"},
  {.key = B_S|B_DOT, .kana = "po"},
  {.key = B_S|B_SLSH, .kana = "che"},

  // --- KC_I シフト (O = KC_I) ---
  {.key = B_I|B_1, .kana = "xyu"},
  {.key = B_I|B_2, .kana = "bya"},
  {.key = B_I|B_3, .kana = "byu"},
  {.key = B_I|B_4, .kana = "byo"},
  {.key = B_I|B_Q, .kana = "hyu"},
  {.key = B_I|B_W, .kana = "syu"},
  {.key = B_I|B_E, .kana = "syo"},
  {.key = B_I|B_R, .kana = "kyu"},
  {.key = B_I|B_T, .kana = "tyu"},
  {.key = B_I|B_A, .kana = "hyo"},
  {.key = B_I|B_F, .kana = "kyo"},
  {.key = B_I|B_G, .kana = "tyo"},
  {.key = B_I|B_Z, .kana = "hya"},
  {.key = B_I|B_C, .kana = "sya"},
  {.key = B_I|B_V, .kana = "kya"},
  {.key = B_I|B_B, .kana = "tya"},

  // --- KC_O シフト (O = KC_O) ---
  {.key = B_O|B_1, .kana = "xyo"},
  {.key = B_O|B_2, .kana = "pya"},
  {.key = B_O|B_3, .kana = "pyu"},
  {.key = B_O|B_4, .kana = "pyo"},
  {.key = B_O|B_Q, .kana = "ryu"},
  {.key = B_O|B_W, .kana = "ju"},
  {.key = B_O|B_E, .kana = "jo"},
  {.key = B_O|B_R, .kana = "gyu"},
  {.key = B_O|B_T, .kana = "nyu"},
  {.key = B_O|B_A, .kana = "ryo"},
  {.key = B_O|B_F, .kana = "gyo"},
  {.key = B_O|B_G, .kana = "nyo"},
  {.key = B_O|B_Z, .kana = "rya"},
  {.key = B_O|B_C, .kana = "ja"},
  {.key = B_O|B_V, .kana = "gya"},
  {.key = B_O|B_B, .kana = "nya"},

  // --- 同手同時押し ---
  {.key = B_R|B_F, .kana = "/"},
  {.key = B_R|B_G, .kana = "/"},
  {.key = B_H|B_U, .kana = "/"},
  {.key = B_F|B_G, .kana = "[]"},
  {.key = B_H|B_J, .kana = "()"},
  {.key = B_F|B_V, .kana = "!"},
  {.key = B_F|B_B, .kana = "!"},
  {.key = B_N|B_J, .kana = "?"},
};

void set_shingeta(uint8_t layer) {
  shingeta_layer = layer;
}

void shingeta_clear(void) {
  keycomb = 0;
  ng_chrcount = 0;
  first_key_time = 0;
  for (int i = 0; i < NGBUFFER; i++) {
    ninputs[i] = 0;
  }
}

void shingeta_on(void) {
  is_shingeta = true;
  shingeta_clear();
  layer_on(shingeta_layer);
  tap_code(KC_LNG1);
}

void shingeta_off(void) {
  is_shingeta = false;
  shingeta_clear();
  layer_off(shingeta_layer);
  tap_code(KC_LNG2);
}

bool shingeta_state(void) {
  return is_shingeta;
}

void shingeta_mode(uint16_t keycode, keyrecord_t *record) {
  if (!is_shingeta) return;
  switch (keycode) {
    case KC_LCTL: case KC_LSFT: case KC_LALT: case KC_LGUI:
    case KC_RCTL: case KC_RSFT: case KC_RALT: case KC_RGUI:
      if (record->event.pressed) {
        n_modifier++;
        layer_off(shingeta_layer);
      } else {
        n_modifier--;
        if (n_modifier == 0) {
          layer_on(shingeta_layer);
        }
      }
      break;
  }
}

void shingeta_type(void) {
  shingeta_keymap bmap;

  // 1. 同時押しテーブルに一致するものがあるかチェック
  for (int i = 0; i < sizeof(nicmap) / sizeof(bmap); i++) {
    memcpy_P(&bmap, &nicmap[i], sizeof(bmap));
    if (keycomb == bmap.key) {
      send_string(bmap.kana);
      shingeta_clear();
      return;
    }
  }

  // 2. 一致しない場合は個別に出力
  for (int j = 0; j < ng_chrcount; j++) {
    uint64_t skey = get_key_bit(ninputs[j]);
    for (int i = 0; i < sizeof(nicmap) / sizeof(bmap); i++) {
      memcpy_P(&bmap, &nicmap[i], sizeof(bmap));
      if (skey == bmap.key) {
        send_string(bmap.kana);
        break;
      }
    }
  }
  shingeta_clear();
}

bool process_shingeta(uint16_t keycode, keyrecord_t *record) {
  if (keycode == SG_TOGG) {
    if (record->event.pressed) {
      if (shingeta_state()) shingeta_off();
      else shingeta_on();
    }
    return false;
  }

  if (!is_shingeta || n_modifier > 0) {
    return true;
  }

  uint64_t kbit = get_key_bit(keycode);
  if (kbit == 0) {
    return true;
  }

  uint16_t curr_time = timer_read();

  if (record->event.pressed) {
    // 1. すでにキーが押されていて、一定時間（TIMEOUT）が経過している場合は、
    //    前の入力を単独打鍵として即座に出力・クリアする
    if (ng_chrcount > 0 && (curr_time - first_key_time > TIMEOUT_THRESHOLD)) {
      shingeta_type();
    }

    // 2. バッファが空、または1文字目が処理済みの場合は新しい入力を受付開始
    if (ng_chrcount == 0) {
      first_key_time = curr_time;
      ninputs[0] = keycode;
      keycomb = kbit;
      ng_chrcount = 1;
      return false;
    }

    // 3. すでに1文字入っている状態で「2つ目のキー」が押された場合（同時押しの判定）
    if (ng_chrcount == 1) {
      ninputs[1] = keycode;
      keycomb |= kbit;
      ng_chrcount = 2;

      // 同時押しテーブルに一致するかチェックして即座に出力
      shingeta_type();
      return false;
    }

    return false;
  } else {
    // キーを離したとき（Release）
    keycomb &= ~kbit;

    // すべてのキーが離されたら、バッファに残っている可能性のある文字をきれいに吐き出す
    if (keycomb == 0 && ng_chrcount > 0) {
      shingeta_type();
    }
    return false;
  }
}
