/*
    swavgen : Simple Swavgen Generator.
    Copyright (C) 2024 Yiannis Michael (ymich9963)

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SWAVGEN_H
#define SWAVGEN_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <limits.h>
#include <float.h>
#include <getopt.h>

#define	WELCOME_STR "swavgen : Simple Swavgen Generator\nBy Yiannis Michael (ymic9963).\n\nTo generate your first sound file, you must specify the wave type with 'swavgen <type>'. This generates a 1 channel, 2 second, 440 Hz wave with IEEE-float 64-bit encoding at 48 kHz. Use the '--help' option for a list of all the settings.\n\n" "This program is distributed in the hope that it will be useful,\nbut WITHOUT ANY WARRANTY; without even the implied warranty of\nMERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the\nGNU General Public License for more details.\n"
#define	VERSION_STR "swavgen : Version 2.0.0\nBy Yiannis Michael (ymic9963).\n\n"

#define	INT24_MAX  0x7FFFFF  //  8388607 or 0b011111111111
#define	INT24_MIN  0x800000  // -8388608 or 0b100000000000
#define	UINT24_MAX 0xFFFFFF  //  8388607 or 0b011111111111

#define	A   87.6
#define	MU  255

/* Check macros */
/* Check if an error occured to exit program */
#define	CHECK_ERR(x) ({ if ((x)) { \
        exit(EXIT_FAILURE); \
        } \
        })

/* Check if a function returns failure */
#define	CHECK_RET(x) ({ if ((x)) { \
        return 1; \
        } \
        })

/* Check if write was succesful by comparing the expected and actual writes */
#define	CHECK_WRITE(x, y) ({ if ((x != y)) { \
        return 1; \
        } \
        })

/* Function macros
 *
 * Incorporated for simple functions with duplicate code.
 * The naming of the structs and functions are very specific so that
 * this kind of macro can work.
 * */

/* Parse optarg */
#define DECLARE_PARSER(type) type parse_##type(char* optarg);
#define DEFINE_PARSER(type, strto, MAX, MIN) \
    type parse_##type(char* optarg)\
    {\
        errno = 0; \
        char* endptr = NULL;\
        type num = strto;\
    \
        if (errno == ERANGE) {\
            fprintf(stderr, "Error with value %s: %s\n", optarg, strerror(errno));\
            exit(EXIT_FAILURE);\
        }\
    \
        if (endptr == optarg || *endptr != '\0') {\
            fprintf(stderr, "Value could not be parsed: %s\n", optarg);\
            exit(EXIT_FAILURE);\
        }\
    \
        if (num > MAX || num < MIN) {\
            fprintf(stderr, "Value out of range: %s\n", optarg);\
            exit(EXIT_FAILURE);\
        }\
    \
        return num;\
    }\

/* Get the string of type */
#define DECLARE_GETSTR(type) const char* get_##type##str(type##_t *val);
#define DEFINE_GETSTR(type, LEN) \
    const char* get_##type##str(type##_t *val)\
    {\
        for(int i = 0; i < LEN; i++) {\
            if (type##s[i].type == *val) return type##s[i].name;\
        }\
    \
        return "";\
    }\

/* Double-to-PCM converters */
#define DECLARE_CONVERTER_PCM_SIGNED(bits) static inline int##bits##_t convert_double_to_pcm_##bits##bit_signed(double sample);
#define DEFINE_CONVERTER_PCM_SIGNED(bits) \
    static inline int##bits##_t convert_double_to_pcm_##bits##bit_signed(double sample)\
    {\
        if (sample >= 0) {\
            return (INT##bits##_MAX * sample);\
        } else {\
            return -(INT##bits##_MIN * sample);\
        }\
    }\

#define DECLARE_CONVERTER_PCM_UNSIGNED(bits) static inline uint##bits##_t convert_double_to_pcm_##bits##bit_unsigned(double sample);
#define DEFINE_CONVERTER_PCM_UNSIGNED(bits) \
    static inline uint##bits##_t convert_double_to_pcm_##bits##bit_unsigned(double sample)\
    {\
        if (sample >= 0) {\
            return ((UINT##bits##_MAX - 1) * 0.5 * sample) + (UINT##bits##_MAX + 1) * 0.5;\
        } else {\
            return ((UINT##bits##_MAX - 1) * 0.5 * sample) + (UINT##bits##_MAX - 1) * 0.5;\
        }\
    }\

/* Member setters */
#define DECLARE_SETTER(type) int set_##type(char *optarg, type##_t *val);
#define DEFINE_SETTER(type, LEN, msg) \
    int set_##type(char *optarg, type##_t *val)\
    {\
        for(int i = 0; i < LEN; i++) {\
            if (!(strcmp(type##s[i].name, optarg))) {\
                *val = type##s[i].type;\
                return 0;\
            }\
        }\
        fprintf(stderr, "ERROR: Unknown " msg " '%s'\n", optarg);\
        return 1;\
    }\

/* PCM encoders */
#define DECLARE_ENCODER_PCM_SIGNED(bits) void encode_pcm_##bits##bit_signed(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);
#define DEFINE_ENCODER_PCM_SIGNED(bits) \
    void encode_pcm_##bits##bit_signed(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)\
    {\
        *encoded_samples = (int##bits##_t*) calloc(swavgen_config->total_number_of_samples, sizeof(int##bits##_t));\
        for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {\
            ((int##bits##_t*) *encoded_samples)[n] = convert_double_to_pcm_##bits##bit_signed(samples[n]);\
        }\
    }\

#define DECLARE_ENCODER_PCM_UNSIGNED(bits) void encode_pcm_##bits##bit_unsigned(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);
#define DEFINE_ENCODER_PCM_UNSIGNED(bits) \
    void encode_pcm_##bits##bit_unsigned(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)\
    {\
        *encoded_samples = (uint##bits##_t*) calloc(swavgen_config->total_number_of_samples, sizeof(uint##bits##_t));\
        for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {\
            ((uint##bits##_t*) *encoded_samples)[n] = convert_double_to_pcm_##bits##bit_signed(samples[n]);\
        }\
    }\

// TODO: X macro for commands and help output
static struct option long_options[] = {
    // TODO: add a header-only command, could be useful for concatinating files with a wav header!
    // TODO: add a sample point command where a single sample point can be given
    // TODO: add using stdout for pipes when no -o or -o - is provided. check chipiti chat
    {"wave",                required_argument, NULL, 'w'},
    {"frequency",           required_argument, NULL, 'f'},
    {"encoding",            required_argument, NULL, 'e'},
    {"period",              required_argument, NULL, 'T'},
    {"sampling-frequency",  required_argument, NULL, 's'},
    {"duration",            required_argument, NULL, 'd'},
    {"total-samples",       required_argument, NULL, 'n'},
    {"amplitude",           required_argument, NULL, 'a'},
    {"sample-length",       required_argument, NULL, 'l'},
    {"representation",      required_argument, NULL, 'r'},
    {"channels",            required_argument, NULL, 'c'},
    {"output",              required_argument, NULL, 'o'},
    {"valid-bits",          required_argument, NULL, 'b'},
    {"channel-mask",        required_argument, NULL, 'm'},
    {"approx",              required_argument, NULL, 'p'},
    {"note",                required_argument, NULL, 'u'},
    {"extensible",          no_argument,       NULL, 'x'},
    {"quiet",               no_argument,       NULL, 'q'},
    {"raw",                 no_argument,       NULL, 'R'},
    {"limit",               no_argument,       NULL, 'L'},
    {"version",             no_argument,       NULL, 'v'},
    {"help",                no_argument,       NULL, 'h'},
    {0, 0, 0, 0}
};

/* data Chunk */
// FIX: Fit sampled_data into the struct.
typedef struct Data_Chunk {
    char chunkID[4];              // "data"
    uint32_t chunk_size;
} data_chunk_t;

/* fact Chunk */
typedef struct Fact_Chunk {
    char chunkID[4];              // "fact"
    uint32_t chunk_size;
    uint32_t dwSampleLength;
} fact_chunk_t;

/* Full format chunk */
typedef struct Format_Chunk {
    char chunkID[4];              // "fmt "
    uint32_t chunk_size;
    uint16_t wFormatTag;
    uint16_t nChannels;
    uint32_t nSamplesPerSec;
    uint32_t nAvgBytesPerSec;
    uint16_t nBlockAlign;
    uint16_t wBitsPerSample;
    uint16_t cbSize;
    uint16_t wValidBitsPerSample;
    uint32_t dwChannelMask;
    uint8_t SubFormat[16];
} fmt_chunk_t;

/* Main RIFF chunk */
typedef struct RIFF_Chunk {
    char chunkID[4];              // "RIFF"
    uint32_t chunk_size;          // Number of chunks containing sample and format information
    char waveID[4];               // "WAVE"
} riff_chunk_t;

//TODO: :.,+4s/pattern/g replaces from current line and next 4
//TODO: Write note on: Cannot use only enum because we compare to optarg to set the value to switch-case on later

/* Wave types */
#define WAVE_TYPES \
    X("sine",     SINE)\
    X("square",   SQUARE)\
    X("triangle", TRIANGLE)\
    X("saw",      SAW)\
    X("random",   RANDOM) 

#define X(name, type) type,
typedef enum {
    WAVE_TYPES
}wave_type_t;
#undef X

typedef struct {
    const char *name;
    const wave_type_t wave_type;
}wave_type_data_t;

#define X(name, type) {name, type},
const wave_type_data_t wave_types[] = {
    WAVE_TYPES
};
#undef X

const uint8_t WAVE_TYPES_LEN = sizeof(wave_types)/sizeof(wave_type_data_t);

/* Encodings */
#define ENCODINGS \
    X("PCM",         WAVE_FORMAT_PCM,        0x0001)\
    X("IEEE-float",  WAVE_FORMAT_IEEE_FLOAT, 0x0003)\
    X("A-law",       WAVE_FORMAT_ALAW,       0x0006)\
    X("Mu-law",      WAVE_FORMAT_MULAW,      0x0007)\
    X("Extensible",  WAVE_FORMAT_EXTENSIBLE, 0xFFFE)

#define X(name, type, val) type = val,
typedef enum {
    ENCODINGS
}encoding_t;
#undef X

typedef struct {
    const char *name;
    const encoding_t encoding;
}encoding_data_t;

#define X(name, type, val) {name, type},
const encoding_data_t encodings[] = {
    ENCODINGS
};
#undef X
const uint8_t ENCODINGS_LEN = sizeof(encodings)/sizeof(encoding_data_t);

/* Representation sign */
typedef enum {
    SIGNED,
    UNSIGNED
}representation_t;

typedef struct {
    const char *name;
    const representation_t representation;
}representation_data_t;

const representation_data_t representations[] = {
    {"signed",     SIGNED},
    {"unsigned",   UNSIGNED},
};
const uint8_t REPRESENTATIONS_LEN = 2;

/* Notes */
typedef float note_t;
typedef struct {
    const char *name;
    const note_t note;
}note_data_t;

const note_data_t notes[] = {
    {"C0", 	    16.351f},
    {"Cs_Db0", 	17.324f},
    {"D0", 	    18.354f},
    {"Ds_Eb0", 	19.445f},
    {"E0", 	    20.601f},
    {"F0", 	    21.827f},
    {"Fs_Gb0", 	23.124f},
    {"G0", 	    24.499f},
    {"Gs_Ab0", 	25.956f},
    {"A0", 	    27.5f},
    {"As_Bb0", 	29.135f},
    {"B0", 	    30.868f},
    {"C1", 	    32.703f},
    {"Cs_Db1", 	34.648f},
    {"D1", 	    36.708f},
    {"Ds_Eb1", 	38.891f},
    {"E1", 	    41.203f},
    {"F1", 	    43.654f},
    {"Fs_Gb1", 	46.249f},
    {"G1", 	    48.999f},
    {"Gs_Ab1", 	51.913f},
    {"A1", 	    55.0f},
    {"As_Bb1", 	58.27f},
    {"B1", 	    61.735f},
    {"C2", 	    65.406f},
    {"Cs_Db2", 	69.296f},
    {"D2", 	    73.416f},
    {"Ds_Eb2", 	77.782f},
    {"E2", 	    82.407f},
    {"F2", 	    87.307f},
    {"Fs_Gb2", 	92.499f},
    {"G2", 	    97.999f},
    {"Gs_Ab2", 	103.826f},
    {"A2", 	    110.0f},
    {"As_Bb2", 	116.541},
    {"B2", 	    123.471},
    {"C3", 	    130.813f},
    {"Cs_Db3", 	138.591f},
    {"D3", 	    146.832f},
    {"Ds_Eb3", 	155.563f},
    {"E3", 	    164.814f},
    {"F3", 	    174.614f},
    {"Fs_Gb3", 	184.997f},
    {"G3", 	    195.998f},
    {"Gs_Ab3", 	207.652f},
    {"A3", 	    220.0f},
    {"As_Bb3", 	233.082f},
    {"B3", 	    246.942f},
    {"C4", 	    261.626f},
    {"Cs_Db4", 	277.183f},
    {"D4", 	    293.665f},
    {"Ds_Eb4", 	311.127f},
    {"E4", 	    329.628f},
    {"F4", 	    349.228f},
    {"Fs_Gb4", 	369.994f},
    {"G4", 	    391.995f},
    {"Gs_Ab4", 	415.305f},
    {"A4", 	    440.0f},
    {"As_Bb4", 	466.164f},
    {"B4", 	    493.883f},
    {"C5", 	    523.251f},
    {"Cs_Db5", 	554.365f},
    {"D5", 	    587.33f},
    {"Ds_Eb5", 	622.254f},
    {"E5", 	    659.255f},
    {"F5", 	    698.456f},
    {"Fs_Gb5", 	739.989f},
    {"G5", 	    783.991f},
    {"Gs_Ab5", 	830.609f},
    {"A5", 	    880.0f},
    {"As_Bb5", 	932.328f},
    {"B5", 	    987.767f},
    {"C6", 	    1046.502f},
    {"Cs_Db6", 	1108.731f},
    {"D6", 	    1174.659f},
    {"Ds_Eb6", 	1244.508f},
    {"E6", 	    1318.51f},
    {"F6", 	    1396.913f},
    {"Fs_Gb6", 	1479.978f},
    {"G6", 	    1567.982f},
    {"Gs_Ab6", 	1661.219f},
    {"A6", 	    1760.0f},
    {"As_Bb6", 	1864.655f},
    {"B6", 	    1975.533f},
    {"C7", 	    2093.005f},
    {"Cs_Db7", 	2217.461f},
    {"D7", 	    2349.318f},
    {"Ds_Eb7", 	2489.016f},
    {"E7", 	    2637.021f},
    {"F7", 	    2793.826f},
    {"Fs_Gb7", 	2959.955f},
    {"G7", 	    3135.964f},
    {"Gs_Ab7", 	3322.438f},
    {"A7", 	    3520.0f},
    {"As_Bb7", 	3729.31f},
    {"B7", 	    3951.066f},
    {"C8", 	    4186.009f},
    {"Cs_Db8", 	4434.922f},
    {"D8", 	    4698.636f},
    {"Ds_Eb8", 	4978.032f},
    {"E8", 	    5274.042f},
    {"F8", 	    5587.652f},
    {"Fs_Gb8", 	5919.91f},
    {"G8", 	    6271.928f},
    {"Gs_Ab8", 	6644.876f},
    {"A8", 	    7040.0f},
    {"As_Bb8", 	7458.62f},
    {"B8", 	    7902.132f},
    {"C9", 	    8372.018f},
    {"Cs_Db9", 	8869.844f},
    {"D9", 	    9397.272f},
    {"Ds_Eb9", 	9956.064f},
    {"E9", 	    10548.084f},
    {"F9", 	    11175.304f},
    {"Fs_Gb9", 	11839.82f},
    {"G9", 	    12543.856f},
    {"Gs_Ab9", 	13289.752f},
    {"A9", 	    14080.0f},
    {"As_Bb9", 	14917.24f},
    {"B9", 	    15804.26f},
};
const uint8_t NOTES_LEN = sizeof(notes)/sizeof(note_data_t);

/* Channel Masks */
#define CHANNEL_MASKS \
    X("FL",   SPEAKER_FRONT_LEFT,              0x1)\
    X("FR",   SPEAKER_FRONT_RIGHT,             0x2)\
    X("FC",   SPEAKER_FRONT_CENTER,            0x4)\
    X("LF",   SPEAKER_LOW_FREQUENCY,           0x8)\
    X("BL",   SPEAKER_BACK_LEFT,               0x10)\
    X("BR",   SPEAKER_BACK_RIGHT,              0x20)\
    X("FLOC", SPEAKER_FRONT_LEFT_OF_CENTER,    0x40)\
    X("FROC", SPEAKER_FRONT_RIGHT_OF_CENTER,   0x80)\
    X("BC",   SPEAKER_BACK_CENTER,             0x100)\
    X("SL",   SPEAKER_SIDE_LEFT,               0x200)\
    X("SR",   SPEAKER_SIDE_RIGHT,              0x400)\
    X("TC",   SPEAKER_TOP_CENTER,              0x800)\
    X("TFL",  SPEAKER_TOP_FRONT_LEFT,          0x1000)\
    X("TFC",  SPEAKER_TOP_FRONT_CENTER,        0x2000)\
    X("TFR",  SPEAKER_TOP_FRONT_RIGHT,         0x4000)\
    X("TBL",  SPEAKER_TOP_BACK_LEFT,           0x8000)\
    X("TBC",  SPEAKER_TOP_BACK_CENTER,         0x10000)\
    X("TBR",  SPEAKER_TOP_BACK_RIGHT,          0x20000)\
    X("SPR",  SPEAKER_RESERVED,                0x80000000)

#define X(name, type, val) type = val,
typedef enum {
    CHANNEL_MASKS
}channel_mask_t;
#undef X

typedef struct {
    const char* name;
    const channel_mask_t channel_mask;
}channel_mask_data_t;

#define X(name, type, val) {name, type},
const channel_mask_data_t channel_masks[] = {
    CHANNEL_MASKS
};
#undef X
const uint8_t CHANNEL_MASKS_LEN = sizeof(channel_masks)/sizeof(channel_mask_data_t);

typedef struct SwavgenConfig swavgen_config_t;

typedef struct SwavgenConfig {
    /* Swavgen properties */
    wave_type_t type;   // wave type
    float a;            // amplitude
    double f;           // tone frequency
    uint32_t f_s;       // sampling frequency
    float duration;     // wave duration
    float T;            // period, in ms
    uint8_t channels;
    size_t total_number_of_samples;
    representation_t representation; // PCM only
    note_t note;         // music note

    /* Output file */
    char *file_name;
    size_t size;

    /* Used in WAVE headers */
    uint8_t bytes_per_sample;
    encoding_t encoding;
    uint16_t valid_bits;
    channel_mask_t channel_mask;
    uint8_t padding;

    /* Number of waves used for approximation */ 
    uint64_t approx;

    /* Strings used internally */
    // char custom_string[MAX_STRING];

    /* Flags */
    bool extensible;
    bool raw;
    bool limit;
    bool quiet;

    /* Function members */
    void (*set_header)(swavgen_config_t*, riff_chunk_t*, fmt_chunk_t*, fact_chunk_t*, data_chunk_t*);
    double (*eqn)(swavgen_config_t*, size_t, size_t);
    int (*encode)(double*, void**, swavgen_config_t*);
    int (*fgen)(swavgen_config_t*);
    int (*write)(FILE*, void*, swavgen_config_t*, riff_chunk_t*, fmt_chunk_t*, fact_chunk_t*, data_chunk_t*);
} swavgen_config_t;

swavgen_config_t init_config();

DECLARE_PARSER(uint8_t)     // parse_uint8_t()
DECLARE_PARSER(uint32_t)    // parse_uint32_t()
DECLARE_PARSER(uint64_t)    // parse_uint64_t()
DECLARE_PARSER(float)       // parse_float()

DECLARE_SETTER(wave_type)       // parse_uint8_t()
DECLARE_SETTER(encoding)        // parse_uint32_t()
DECLARE_SETTER(representation)  // parse_uint64_t()
DECLARE_SETTER(note)            // parse_float()
int set_channel_mask(char *optarg, channel_mask_t* channel_mask);

int get_options(int argc, char** argv, swavgen_config_t *swavgen_config);

void wave_generator(swavgen_config_t *swavgen_config, double **samples);
static inline double eqn_sine(swavgen_config_t *swavgen_config, size_t n, size_t k);
static inline double eqn_square(swavgen_config_t *swavgen_config, size_t n, size_t k);
static inline double eqn_triangle(swavgen_config_t *swavgen_config, size_t n, size_t k);
static inline double eqn_saw(swavgen_config_t *swavgen_config, size_t n, size_t k);
static inline double eqn_random(swavgen_config_t *swavgen_config, size_t n, size_t k);

void wave_generator_approx(swavgen_config_t *swavgen_config, double **samples);
static inline double eqn_square_approx(swavgen_config_t *swavgen_config, size_t n, size_t k);
static inline double eqn_triangle_approx(swavgen_config_t *swavgen_config, size_t n, size_t k);
static inline double eqn_saw_approx(swavgen_config_t *swavgen_config, size_t n, size_t k);

static inline void limit(double **samples, size_t N);
static inline int8_t sgn(double x);

int fwrite_data(FILE *file, void *sampled_data, swavgen_config_t *swavgen_config);

DECLARE_CONVERTER_PCM_SIGNED(8)  // convert_double_to_pcm_8bit_signed()
DECLARE_CONVERTER_PCM_SIGNED(16) // convert_double_to_pcm_16bit_signed()
int32_t convert_double_to_pcm_24bit_signed(double sample);
DECLARE_CONVERTER_PCM_SIGNED(32) // convert_double_to_pcm_32bit_signed()

DECLARE_CONVERTER_PCM_UNSIGNED(8)  // convert_double_to_pcm_8bit_unsigned()
DECLARE_CONVERTER_PCM_UNSIGNED(16) // convert_double_to_pcm_16bit_unsigned()
uint32_t convert_double_to_pcm_24bit_unsigned(double sample);
DECLARE_CONVERTER_PCM_UNSIGNED(32) // convert_double_to_pcm_32bit_unsigned()

void set_header_pcm(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int encode_pcm(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);
DECLARE_ENCODER_PCM_SIGNED(8)    // encode_pcm_8bit_signed()
DECLARE_ENCODER_PCM_SIGNED(16)   // encode_pcm_16bit_signed()
DECLARE_ENCODER_PCM_SIGNED(24)   // encode_pcm_24bit_signed()
DECLARE_ENCODER_PCM_SIGNED(32)   // encode_pcm_32bit_signed()
DECLARE_ENCODER_PCM_UNSIGNED(8)  // encode_pcm_8bit_unsigned()
DECLARE_ENCODER_PCM_UNSIGNED(16) // encode_pcm_16bit_unsigned()
DECLARE_ENCODER_PCM_UNSIGNED(24) // encode_pcm_24bit_unsigned()
DECLARE_ENCODER_PCM_UNSIGNED(32) // encode_pcm_32bit_unsigned()

void set_header_ieee_float(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int encode_ieee_float(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);
void encode_ieee_float_32bit(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);
void encode_ieee_float_64bit(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);

void set_header_a_law(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int encode_companding(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);
int8_t convert_pcm_16bit_signed_to_a_law(int16_t x);
void encode_a_law(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);

void set_header_mu_law(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int8_t convert_pcm_16bit_signed_to_mu_law(int16_t x);
void encode_mu_law(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config);

void set_header_extensible(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);

int write_pcm(FILE *file, void *sampled_data, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int write_non_pcm(FILE *file, void *sampled_data, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int write_extensible(FILE *file, void *sampled_data, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);
int write_raw(FILE *file, void *sampled_data, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk);

char *get_strftime_string(char *str);

DECLARE_GETSTR(wave_type)       // get_wave_typestr()
DECLARE_GETSTR(encoding)        // get_encodingstr()
DECLARE_GETSTR(representation)  // get_representationstr() 
DECLARE_GETSTR(note)            // get_notestr() 

void output_file_details(swavgen_config_t *swavgen_config);
int output_help();

#endif /* SWAVGEN_H_ */
