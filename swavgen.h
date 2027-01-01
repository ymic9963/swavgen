/*
    swavgen : Simple Wav(e) Generator.
    Copyright (C) 2027 Yiannis Michael (ymic9963)

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#ifndef SWAVGEN_H
#define SWAVGEN_H

#define _POSIX_C_SOURCE 202405L

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <float.h>
#include <getopt.h>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

#ifndef M_PI
#define M_PI 4 * atan(1)
#endif

#define	WELCOME_STR "swavgen : Simple Wav(e) Generator\n"\
                    "Copyright (C) 2027 Yiannis Michael (ymic9963)\n" \
                    "\n"\
                    "Specify any option from -h/--help to generate a WAV file\n"\
                    "\n"\
                    "License GPLv3+: GNU GPL version 3 or later <https://gnu.org/licenses/gpl.html>\n" \
                    "This is free software: you are free to change and redistribute it.\n"\
                    "There is NO WARRANTY, to the extent permitted by law.\n"\

#define VERSION_STR_SHORT "swavgen v2.0.0"

#define	VERSION_STR VERSION_STR_SHORT"\n"\
                    "Copyright (C) 2027 Yiannis Michael (ymic9963)\n" \
                    "License GPLv3+: GNU GPL version 3 or later <https://gnu.org/licenses/gpl.html>\n" \
                    "This is free software: you are free to change and redistribute it.\n"\
                    "There is NO WARRANTY, to the extent permitted by law.\n"\

#define	INT24_MAX  0x7FFFFF  //  8388607 or 0b011111111111
#define	INT24_MIN  0x800000  // -8388608 or 0b100000000000
#define	UINT24_MAX 0xFFFFFF  //  8388607 or 0b011111111111

#define	A   87.6
#define	MU  255

/* Check macros */
/* Check if an error occured to exit program */
#define	CHECK_ERR(x) if ((x)) { \
        exit(EXIT_FAILURE); \
        } \

/* Check if a function returns failure */
#define	CHECK_RET(x) if ((x)) { \
        return 1; \
        } \

/* Check if write was succesful by comparing the expected and actual writes */
#define	CHECK_WRITE(x, y) if (((x) != (y))) { \
        return 1; \
        } \

/* Function macros
 *
 * Incorporated for simple functions with duplicate code.
 * The naming of the structs and functions are very specific so that
 * this kind of macro can work.
 * */

/* Parse optarg */
#define DEFINE_PARSER(type, strto, MAX, MIN) \
    type parse_##type(char *_optarg)\
    {\
        errno = 0; \
        char *endptr = NULL;\
        type num = (type) strto;\
    \
        if (errno == ERANGE) {\
            fprintf(stderr, "Error with value %s: %s\n", _optarg, strerror(errno));\
            exit(EXIT_FAILURE);\
        }\
    \
        if (endptr == _optarg || *endptr != '\0') {\
            fprintf(stderr, "Value could not be parsed: %s\n", _optarg);\
            exit(EXIT_FAILURE);\
        }\
    \
        if (num > MAX || num < MIN) {\
            fprintf(stderr, "Value out of range: %s\n", _optarg);\
            exit(EXIT_FAILURE);\
        }\
    \
        return num;\
    }\

/* Get the string of type */
#define DEFINE_GETSTR(type, LEN) \
    const char *get_##type##str(type##_t *val)\
    {\
        for(int i = 0; i < LEN; i++) {\
            if (type##s[i].type == *val) return type##s[i].name;\
        }\
    \
        return "";\
    }\

/* Double-to-PCM converters */
#define DEFINE_CONVERTER_PCM_SIGNED(bits) \
    static inline int##bits##_t convert_double_to_pcm_##bits##bit_signed(double sample)\
    {\
        if (sample >= 0) {\
            return (int##bits##_t) (INT##bits##_MAX * sample);\
        } else {\
            return (int##bits##_t) -(INT##bits##_MIN * sample);\
        }\
    }\

#define DEFINE_CONVERTER_PCM_UNSIGNED(bits) \
    static inline uint##bits##_t convert_double_to_pcm_##bits##bit_unsigned(double sample)\
    {\
        if (sample >= 0) {\
            return (uint##bits##_t) (((UINT##bits##_MAX - 1) * 0.5 * sample) + (UINT##bits##_MAX + 1) * 0.5);\
        } else {\
            return (uint##bits##_t) (((UINT##bits##_MAX - 1) * 0.5 * sample) + (UINT##bits##_MAX - 1) * 0.5);\
        }\
    }\

/* Member setters */
#define DEFINE_SETTER(type, LEN, msg) \
    int set_##type(char *_optarg, type##_t *val)\
    {\
        for(int i = 0; i < LEN; i++) {\
            if (!(strcmp(type##s[i].name, _optarg))) {\
                *val = type##s[i].type;\
                return 0;\
            }\
        }\
        fprintf(stderr, "ERROR: Unknown " msg " '%s'\n", _optarg);\
        return 1;\
    }\

/* PCM encoders */
#define DEFINE_ENCODER_PCM_SIGNED(bits) \
    void encode_pcm_##bits##bit_signed(swavgen_config_t *config, double *samples, void **encoded_samples)\
    {\
        *encoded_samples = (int##bits##_t*) calloc(config->total_number_of_samples, sizeof(int##bits##_t));\
        for (size_t n = 0; n < config->total_number_of_samples; n++) {\
            ((int##bits##_t*) *encoded_samples)[n] = (int##bits##_t) convert_double_to_pcm_##bits##bit_signed(samples[n]);\
        }\
    }\

#define DEFINE_ENCODER_PCM_UNSIGNED(bits) \
    void encode_pcm_##bits##bit_unsigned(swavgen_config_t *config, double *samples, void **encoded_samples)\
    {\
        *encoded_samples = (uint##bits##_t*) calloc(config->total_number_of_samples, sizeof(uint##bits##_t));\
        for (size_t n = 0; n < config->total_number_of_samples; n++) {\
            ((uint##bits##_t*) *encoded_samples)[n] = (uint##bits##_t) convert_double_to_pcm_##bits##bit_signed(samples[n]);\
        }\
    }\

/* PCM fprintfs() */
#define DEFINE_FPRINTFS_PCM(bits, representation, format, cast) \
    int fprintfs_pcm_##bits##bit_##representation(FILE *file, void *encoded_samples, size_t n)\
    {\
        return fprintf(file, format"\n", ((cast*) encoded_samples)[n]);\
    }\

/* Option macro to store options for getopt_long() and print_help() */
#define OPTION_LIST \
    X("frequency",           required_argument, 'f', "Wave frequency in Hertz")\
    X("wave",                required_argument, 'w', "Wave type. Available ones are 'sine', 'saw', 'square', 'triangle', 'random'")\
    X("encoding",            required_argument, 'e', "Encoding used for sampled data. Available encodings are 'IEEE-float' (64/32-bit), 'PCM' (signed/unsigned 8/16/24/32-bit), 'A-law', and 'Mu-law'")\
    X("period",              required_argument, 'T', "Wave period in seconds")\
    X("sampling-frequency",  required_argument, 's', "Wave sampling frequency in Hertz")\
    X("duration",            required_argument, 'd', "Wave duration in seconds")\
    X("total-samples",       required_argument, 'N', "Wave total number of samples. Specifying affects the wave duration")\
    X("amplitude",           required_argument, 'a', "Wave amplitude")\
    X("sample-length",       required_argument, 'l', "Encoded wave sample length in bits. Must be divisible by 8 and is only used in 'PCM' encoding")\
    X("representation",      required_argument, 'r', "Choose between 'signed' and 'unsigned' PCM encoding")\
    X("channels",            required_argument, 'c', "Number of channels to be used per frame")\
    X("output",              required_argument, 'o', "Output file name. Use '-' for stdout")\
    X("valid-bits",          required_argument, 'b', "Valid bits in the sample. Doesn't seem to do anything and is purely informational. Must be less than the sample length")\
    X("channel-mask",        required_argument, 'm', "Comma separated channel mask to be used for panning. Select from '-C/--channel-mask-list'")\
    X("approx",              required_argument, 'p', "Amount of waves to use to approximate the final wave using additive synthesis instead of pure digitally created waves")\
    X("note",                required_argument, 'u', "Note using Scientific Pitch Notation e.g. C4, A#5, Bb3")\
    X("seed",                required_argument, 'S', "Seed to use for generating a random wave")\
    X("phase",               required_argument, 'P', "Phase offset in degrees")\
    X("extensible",          no_argument,       'x', "Use WAV Extensible format")\
    X("numerical",           no_argument,       'n', "Write numerical data. Set -r/--raw as well to skip header output")\
    X("quiet",               no_argument,       'q', "Silence the final output details")\
    X("raw",                 no_argument,       'R', "Output only the data without a WAV header, padding, or LIST chunk")\
    X("limiter",             no_argument,       'L', "Limit the wave samples between -1/+1")\
    X("channel-mask-list",   no_argument,       'C', "Print the available channel masks")\
    X("no-list-chunk",       no_argument,       'K', "Don't write a LIST INFO chunk containing swavgen and version in ISFT tag")\
    X("version",             no_argument,       'v', "Version info")\
    X("help",                no_argument,       'h', "Print this page")

#define GETOPT_OPTIONS "f:w:e:T:s:d:N:a:l:r:c:o:b:m:p:u:P:xnqRLCKvh"

#define X(long, arg, short, desc) {long, arg, NULL, short},
static struct option long_options[] = {
    OPTION_LIST
    {0, 0, 0, 0}
};
#undef X

typedef struct Tag_Chunk {
    char tagID[4];
    uint32_t tag_size;
    char text[16];   // can be any size text
    // padding can added if tag size is odd
}tag_chunk_t;

typedef struct LIST_INFO_Chunk {
    char chunkID[4];              // "LIST"
    uint32_t chunk_size;
    char list_type[4];            // "INFO"
    tag_chunk_t tags;
}list_info_chunk_t;

/* data Chunk */
// FIX: Fit sampled_data into the struct.
typedef struct Data_Chunk {
    char chunkID[4];              // "data"
    uint32_t chunk_size;
}data_chunk_t;

/* fact Chunk */
typedef struct Fact_Chunk {
    char chunkID[4];              // "fact"
    uint32_t chunk_size;
    uint32_t dwSampleLength;
}fact_chunk_t;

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
}fmt_chunk_t;

/* Main RIFF chunk */
typedef struct RIFF_Chunk {
    char chunkID[4];              // "RIFF"
    uint32_t chunk_size;          // Number of chunks containing sample and format information
    char waveID[4];               // "WAVE"
} riff_chunk_t;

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

const uint8_t WAVE_TYPES_SIZE = sizeof(wave_types)/sizeof(wave_type_data_t);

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
const uint8_t ENCODINGS_SIZE = sizeof(encodings)/sizeof(encoding_data_t);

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
const uint8_t REPRESENTATIONS_SIZE = 2;

/* Notes */
typedef float note_t;
typedef struct {
    const char *name;
    const note_t note;
}note_data_t;

const note_data_t notes[] = {
    {"C0", 	    16.351f},
    {"C#0",     17.324f},
    {"Db0", 	17.324f},
    {"D0", 	    18.354f},
    {"D#0", 	19.445f},
    {"Eb0", 	19.445f},
    {"E0", 	    20.601f},
    {"F0", 	    21.827f},
    {"F#0", 	23.124f},
    {"Gb0", 	23.124f},
    {"G0", 	    24.499f},
    {"G#0", 	25.956f},
    {"Ab0", 	25.956f},
    {"A0", 	    27.5f},
    {"A#0", 	29.135f},
    {"Bb0", 	29.135f},
    {"B0", 	    30.868f},
    {"C1", 	    32.703f},
    {"C#1", 	34.648f},
    {"Db1", 	34.648f},
    {"D1", 	    36.708f},
    {"D#1", 	38.891f},
    {"Eb1", 	38.891f},
    {"E1", 	    41.203f},
    {"F1", 	    43.654f},
    {"F#1", 	46.249f},
    {"Gb1", 	46.249f},
    {"G1", 	    48.999f},
    {"G#1", 	51.913f},
    {"Ab1", 	51.913f},
    {"A1", 	    55.0f},
    {"A#1", 	58.27f},
    {"Bb1", 	58.27f},
    {"B1", 	    61.735f},
    {"C2", 	    65.406f},
    {"C#2", 	69.296f},
    {"Db2", 	69.296f},
    {"D2", 	    73.416f},
    {"D#2", 	77.782f},
    {"Eb2", 	77.782f},
    {"E2", 	    82.407f},
    {"F2", 	    87.307f},
    {"F#2", 	92.499f},
    {"Gb2", 	92.499f},
    {"G2", 	    97.999f},
    {"G#2", 	103.826f},
    {"Ab2", 	103.826f},
    {"A2", 	    110.0f},
    {"A#2", 	116.541f},
    {"Bb2", 	116.541f},
    {"B2", 	    123.471f},
    {"C3", 	    130.813f},
    {"C#3", 	138.591f},
    {"Db3", 	138.591f},
    {"D3", 	    146.832f},
    {"D#3", 	155.563f},
    {"Eb3", 	155.563f},
    {"E3", 	    164.814f},
    {"F3", 	    174.614f},
    {"F#3", 	184.997f},
    {"Gb3", 	184.997f},
    {"G3", 	    195.998f},
    {"G#3", 	207.652f},
    {"Ab3", 	207.652f},
    {"A3", 	    220.0f},
    {"A#3", 	233.082f},
    {"Bb3", 	233.082f},
    {"B3", 	    246.942f},
    {"C4", 	    261.626f},
    {"C#4", 	277.183f},
    {"Db4", 	277.183f},
    {"D4", 	    293.665f},
    {"D#4", 	311.127f},
    {"Eb4", 	311.127f},
    {"E4", 	    329.628f},
    {"F4", 	    349.228f},
    {"F#4", 	369.994f},
    {"Gb4", 	369.994f},
    {"G4", 	    391.995f},
    {"G#4", 	415.305f},
    {"Ab4", 	415.305f},
    {"A4", 	    440.0f},
    {"A#4", 	466.164f},
    {"Bb4", 	466.164f},
    {"B4", 	    493.883f},
    {"C5", 	    523.251f},
    {"C#5", 	554.365f},
    {"Db5", 	554.365f},
    {"D5", 	    587.33f},
    {"D#5", 	622.254f},
    {"Eb5", 	622.254f},
    {"E5", 	    659.255f},
    {"F5", 	    698.456f},
    {"F#5", 	739.989f},
    {"Gb5", 	739.989f},
    {"G5", 	    783.991f},
    {"G#5", 	830.609f},
    {"Ab5", 	830.609f},
    {"A5", 	    880.0f},
    {"A#5", 	932.328f},
    {"Bb5", 	932.328f},
    {"B5", 	    987.767f},
    {"C6", 	    1046.502f},
    {"C#6", 	1108.731f},
    {"Db6", 	1108.731f},
    {"D6", 	    1174.659f},
    {"D#6", 	1244.508f},
    {"Eb6", 	1244.508f},
    {"E6", 	    1318.51f},
    {"F6", 	    1396.913f},
    {"F#6", 	1479.978f},
    {"Gb6", 	1479.978f},
    {"G6", 	    1567.982f},
    {"G#6", 	1661.219f},
    {"Ab6", 	1661.219f},
    {"A6", 	    1760.0f},
    {"A#6", 	1864.655f},
    {"Bb6", 	1864.655f},
    {"B6", 	    1975.533f},
    {"C7", 	    2093.005f},
    {"C#7", 	2217.461f},
    {"Db7", 	2217.461f},
    {"D7", 	    2349.318f},
    {"D#7", 	2489.016f},
    {"Eb7", 	2489.016f},
    {"E7", 	    2637.021f},
    {"F7", 	    2793.826f},
    {"F#7", 	2959.955f},
    {"Gb7", 	2959.955f},
    {"G7", 	    3135.964f},
    {"G#7", 	3322.438f},
    {"Ab7", 	3322.438f},
    {"A7", 	    3520.0f},
    {"A#7", 	3729.31f},
    {"Bb7", 	3729.31f},
    {"B7", 	    3951.066f},
    {"C8", 	    4186.009f},
    {"C#8", 	4434.922f},
    {"Db8", 	4434.922f},
    {"D8", 	    4698.636f},
    {"D#8", 	4978.032f},
    {"Eb8", 	4978.032f},
    {"E8", 	    5274.042f},
    {"F8", 	    5587.652f},
    {"F#8", 	5919.91f},
    {"Gb8", 	5919.91f},
    {"G8", 	    6271.928f},
    {"G#8", 	6644.876f},
    {"Ab8", 	6644.876f},
    {"A8", 	    7040.0f},
    {"A#8", 	7458.62f},
    {"Bb8", 	7458.62f},
    {"B8", 	    7902.132f},
    {"C9", 	    8372.018f},
    {"C#9", 	8869.844f},
    {"Db9", 	8869.844f},
    {"D9", 	    9397.272f},
    {"D#9", 	9956.064f},
    {"Eb9", 	9956.064f},
    {"E9", 	    10548.084f},
    {"F9", 	    11175.304f},
    {"F#9", 	11839.82f},
    {"Gb9", 	11839.82f},
    {"G9", 	    12543.856f},
    {"G#9", 	13289.752f},
    {"Ab9", 	13289.752f},
    {"A9", 	    14080.0f},
    {"A#9", 	14917.24f},
    {"Bb9", 	14917.24f},
    {"B9", 	    15804.26f},
};
const uint8_t NOTES_SIZE = sizeof(notes)/sizeof(note_data_t);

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

#define X(name, type, val) type,
typedef enum {
    CHANNEL_MASKS
}channel_mask_t;
#undef X

typedef struct {
    const char* name;
    const channel_mask_t channel_mask;
    const uint32_t val;
}channel_mask_data_t;

#define X(name, type, val) {name, type, val},
const channel_mask_data_t channel_masks[] = {
    CHANNEL_MASKS
};
#undef X
const uint8_t CHANNEL_MASKS_SIZE = sizeof(channel_masks)/sizeof(channel_mask_data_t);

#define COMMENT_CODES_LIST \
    X(COMMENT_NONE, "None")\
    X(COMMENT_WAV_UNISGNED_PCM, "WAV format only supports 8-bit unsigned PCM\n")\
    X(COMMENT_RANDOM_APPROX, "Approximating random waves makes no sense\n")\
    X(COMMENT_SAW_APPROX_PCM, "Encoding causes some samples to flip around because of Gibbs phenomenon\n")\

#define X(type, comment) type,
typedef enum {
    COMMENT_CODES_LIST
}comment_t;
#undef X

typedef struct SwavgenConfig swavgen_config_t;

typedef struct SwavgenConfig {
    /* Swavgen properties */
    wave_type_t type;  // wave type
    double a;          // amplitude
    double f;          // tone frequency
    uint32_t f_s;      // sampling frequency
    double duration;   // wave duration
    double T;          // period, in ms
    uint8_t channels;
    size_t total_number_of_samples;
    representation_t representation; // PCM only
    note_t note;       // music note
    uint32_t seed;     // srand() seed
    double phase_rad;  // phase offset
    double phase_deg;
    size_t sample_offset;
    comment_t comment_code;

    /* Output file */
    char *filename;
    size_t size;

    /* Used in WAVE headers */
    uint8_t bytes_per_sample;
    encoding_t encoding;
    uint16_t valid_bits;
    channel_mask_t channel_mask;
    uint8_t padding;    // added if data chunk size is odd

    /* Number of waves used for approximation */ 
    uint64_t approx;

    /* Strings used internally */
    // char custom_string[MAX_STRING];

    /* Flags */
    bool extensible;
    bool raw;
    bool limiter;
    bool quiet;
    bool numerical;
    bool no_list_chunk;

    /* Function members */
    void (*set_header)(swavgen_config_t*, riff_chunk_t*, fmt_chunk_t*, fact_chunk_t*, data_chunk_t*);
    double (*eqn)(swavgen_config_t*, size_t, size_t);
    int (*encode)(swavgen_config_t*, double*, void**);
    int (*fgen)(swavgen_config_t*);
    int (*write)(swavgen_config_t*, FILE*, void*, riff_chunk_t*, fmt_chunk_t*, fact_chunk_t*, data_chunk_t*, list_info_chunk_t*);
    int (*fprintfs)(FILE*, void*, size_t n); // fprintf sample
} swavgen_config_t;

swavgen_config_t init_config(void);
list_info_chunk_t init_list_info(void);

uint8_t parse_uint8_t(char *_optarg);
uint32_t parse_uint32_t(char *_optarg);
uint64_t parse_uint64_t(char *_optarg);
double parse_double(char *_optarg);

int set_functions(swavgen_config_t *config);
int set_wave_type(char *_optarg, wave_type_t *val);
int set_encoding(char *_optarg, encoding_t *val);
int set_representation(char *_optarg, representation_t *val);
int set_note(char *_optarg, note_t *val);
int set_channel_mask(char *optarg, channel_mask_t* channel_mask);

int subcmd_convert(char *arg);

int get_options(int argc, char** argv, swavgen_config_t *config);

void wave_generator(swavgen_config_t *config, double **samples);
static inline double eqn_sine(swavgen_config_t *config, size_t n, size_t k);
static inline double eqn_square(swavgen_config_t *config, size_t n, size_t k);
static inline double eqn_triangle(swavgen_config_t *config, size_t n, size_t k);
static inline double eqn_saw(swavgen_config_t *config, size_t n, size_t k);
static inline double eqn_random(swavgen_config_t *config, size_t n, size_t k);

void wave_generator_approx(swavgen_config_t *config, double **samples);
static inline double eqn_square_approx(swavgen_config_t *config, size_t n, size_t k);
static inline double eqn_triangle_approx(swavgen_config_t *config, size_t n, size_t k);
static inline double eqn_saw_approx(swavgen_config_t *config, size_t n, size_t k);

static inline void limiter(double **samples, size_t N);
static inline int8_t sgn(double x);

void set_header_pcm(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk);
int fprintfs_pcm_8bit_signed(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_16bit_signed(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_24bit_signed(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_32bit_signed(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_8bit_unsigned(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_16bit_unsigned(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_24bit_unsigned(FILE *file, void *encoded_samples, size_t n);
int fprintfs_pcm_32bit_unsigned(FILE *file, void *encoded_samples, size_t n);
static inline int8_t convert_double_to_pcm_8bit_signed(double sample);
static inline int16_t convert_double_to_pcm_16bit_signed(double sample);
static inline int32_t convert_double_to_pcm_24bit_signed(double sample);
static inline int32_t convert_double_to_pcm_32bit_signed(double sample);
static inline uint8_t convert_double_to_pcm_8bit_unsigned(double sample);
static inline uint16_t convert_double_to_pcm_16bit_unsigned(double sample);
static inline uint32_t convert_double_to_pcm_24bit_unsigned(double sample);
static inline uint32_t convert_double_to_pcm_32bit_unsigned(double sample);
int encode_pcm(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_8bit_signed(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_16bit_signed(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_24bit_signed(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_32bit_signed(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_8bit_unsigned(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_16bit_unsigned(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_24bit_unsigned(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_pcm_32bit_unsigned(swavgen_config_t *config, double *samples, void **encoded_samples);

void set_header_ieee_float(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk);
int fprintfs_ieee_float_32bit(FILE *file, void *encoded_samples, size_t n);
int fprintfs_ieee_float_64bit(FILE *file, void *encoded_samples, size_t n);
int encode_ieee_float(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_ieee_float_32bit(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_ieee_float_64bit(swavgen_config_t *config, double *samples, void **encoded_samples);

void set_header_a_law(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk);
int fprintfs_companding(FILE *file, void *encoded_samples, size_t n);
int8_t convert_pcm_16bit_signed_to_a_law(int16_t x);
int encode_companding(swavgen_config_t *config, double *samples, void **encoded_samples);
void encode_a_law(swavgen_config_t *config, double *samples, void **encoded_samples);

void set_header_mu_law(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk);
int8_t convert_pcm_16bit_signed_to_mu_law(int16_t x);
void encode_mu_law(swavgen_config_t *config, double *samples, void **encoded_samples);

void set_header_extensible(swavgen_config_t *config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk);

int fwrite_samples(FILE *file, void *sampled_data, swavgen_config_t *config);

int write_pcm(swavgen_config_t *config, FILE *file, void *sampled_data, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk, list_info_chunk_t *list_info_chunk);
int write_non_pcm(swavgen_config_t *config, FILE *file, void *sampled_data, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk, list_info_chunk_t *list_info_chunk);
int write_extensible(swavgen_config_t *config, FILE *file, void *sampled_data, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk, list_info_chunk_t *list_info_chunk);
int write_raw(swavgen_config_t *config, FILE *file, void *sampled_data, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t *fact_chunk, data_chunk_t *data_chunk, list_info_chunk_t *list_info_chunk);

__attribute__((format(strftime, 1, 0))) char *get_strftime_string(char *str);

const char *get_wave_typestr(wave_type_t *val);
const char *get_encodingstr(encoding_t *val);
const char *get_representationstr(representation_t *val);
const char *get_notestr(note_t *val);
const char *get_channel_maskstr(channel_mask_t *channel_mask);
const char* get_commentstr(comment_t *comment);

void print_file_details(swavgen_config_t *config);
void print_channel_masks(void);
void print_help(void);

#endif // SWAVGEN_H_
