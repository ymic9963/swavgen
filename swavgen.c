/*
    swavgen : Simple Wave Generator.
    Copyright (C) 2027 Yiannis Michael (ymic9963)

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include "swavgen.h"

swavgen_config_t init_config()
{
    swavgen_config_t swavgen_config = {0};

    swavgen_config.type = SINE;
    swavgen_config.a = 1.0f;
    swavgen_config.f_s = 48000;
    swavgen_config.duration = 1.0f;
    swavgen_config.T = 1.0f / 440.0f; // 1 / f
    swavgen_config.channels = 1;
    swavgen_config.file_name = "";
    swavgen_config.encoding = WAVE_FORMAT_IEEE_FLOAT;
    swavgen_config.bytes_per_sample = 8; // default to 64-bit samples
    swavgen_config.valid_bits = 8 * 8; // bytes_per_sample * 8
    swavgen_config.representation = SIGNED;

    return swavgen_config;
}

DEFINE_PARSER(uint8_t, strtol(optarg, &endptr, 10), UINT8_MAX, 0)       // parse_uint8_t()
DEFINE_PARSER(uint32_t, strtoul(optarg, &endptr, 10), UINT32_MAX, 0)    // parse_uint32_t()
DEFINE_PARSER(uint64_t, strtoul(optarg, &endptr, 10), UINT64_MAX, 0)    // parse_uint64_t()
DEFINE_PARSER(float, strtof(optarg, &endptr), FLT_MAX, FLT_MIN)         // parse_float()

DEFINE_SETTER(wave_type, WAVE_TYPES_LEN, "wave type")                       // set_wave_type()
DEFINE_SETTER(encoding, ENCODINGS_LEN, "encoding")                          // set_encoding()
DEFINE_SETTER(representation, REPRESENTATIONS_LEN, "binary representation") // set_representation()
DEFINE_SETTER(note, NOTES_LEN, "note")                                      // set_note()

int set_channel_mask(char *optarg, channel_mask_t* channel_mask)
{
    char *channel_mask_token = strtok(optarg, ",.-");
    uint32_t mask = 0;

    while (channel_mask_token != NULL) {
        for (int i = 0; i < CHANNEL_MASKS_LEN; i++) {
            if (!(strcmp(channel_masks[i].name, channel_mask_token))) {
                mask |= channel_masks[i].channel_mask;
            }
        }

        channel_mask_token = strtok(NULL, ",.-");
    }

    *channel_mask = mask;

    return 0;
}

// TODO: make notes on using strtol(), strtof() etc. for parsing.
// sscanf() is not a good idea because it skips characters: e.g. 123ab is valid input
int get_options(int argc, char **argv, swavgen_config_t *swavgen_config)
{
    if (argc == 1) {
        fprintf(stdout, WELCOME_STR);

        return 1;
    }

    // TODO: convert subcommand...maybe separate getopt?
    if (!(strcmp("convert", argv[1]))) {

        return 1;
    }

    int c = 0;
    while((c = getopt_long(argc, argv,
                "w:f:e:T:s:d:n:a:l:r:c:o:b:m:p:u:x:qRLvh",
                long_options, NULL)) != -1) {
        switch(c) {
            case 'w':
                CHECK_RET(set_wave_type(optarg, &swavgen_config->type));
                break;
            case 'e':
                CHECK_RET(set_encoding(optarg, &swavgen_config->encoding));
                break;
            case 'f':
                swavgen_config->f = parse_float(optarg);
                swavgen_config->T = 1.0f / swavgen_config->f;
                break;
            case 'T':
                swavgen_config->T = parse_float(optarg);
                swavgen_config->f = 1 / swavgen_config->T;
                break;
            case 's':
                swavgen_config->f_s = parse_uint32_t(optarg);
                break;
            case 'd':
                swavgen_config->duration = parse_float(optarg);
                break;
            case 'n':
                swavgen_config->total_number_of_samples = parse_uint64_t(optarg);
                break;
            case 'a':
                swavgen_config->a = parse_float(optarg);
                break;
            case 'l':
                swavgen_config->valid_bits = parse_uint8_t(optarg);
                swavgen_config->bytes_per_sample = swavgen_config->valid_bits / 8; // variable is called bytes but it's inputted as bits.
                break;
            case 'r':
                CHECK_RET(set_representation(optarg, &swavgen_config->representation));
                break;
            case 'c':
                swavgen_config->channels = parse_uint8_t(optarg);
                break;
            case 'm':
                CHECK_RET(set_channel_mask(optarg, &swavgen_config->channel_mask));
                break;
            case 'o':
                printf("option -o with value `%s'\n", optarg);
                break;
            case 'x':
                swavgen_config->extensible = true;
                break;
            case 'q':
                swavgen_config->quiet = true;
                break;
            case 'b':
                swavgen_config->valid_bits = parse_uint8_t(optarg);
                break;
            case 'p':
                swavgen_config->approx = parse_uint64_t(optarg);
                break;
            case 'u':
                CHECK_RET(set_note(optarg, (&swavgen_config->note)));
                swavgen_config->f = swavgen_config->note;
                break;
            case 'R':
                swavgen_config->raw = true;
                break;
            case 'L':
                swavgen_config->limit = true;
                break;
            case 'v':
                printf(VERSION_STR);
                return 1;
            case 'h':
                output_help();
                return 1;
            case '?':
            default:
                return 1;
        }
    }

    if (swavgen_config->f == 0) {
        fprintf(stderr, "ERROR: You must specify the frequency with -f/--frequency or a music note with -u/--note\n");

        return 1;
    }

    /* Need to check if valid bits are not more than 8 * bytes_per_sample
     * Also need to check if settings are used that require the extenisble option
     * */
    if (swavgen_config->valid_bits > swavgen_config->bytes_per_sample * 8) {
        fprintf(stderr, "ERROR: Valid bits must not be more than the bits per sample\n");

        return 1;
    }

    if (swavgen_config->channel_mask != 0 && swavgen_config->extensible == 0) {
        fprintf(stderr, "ERROR: If using channel masks, the extensible format must be enabled with '-x' or '--extensible'\n");

        return 1;
    }

    swavgen_config->total_number_of_samples = swavgen_config->f_s * swavgen_config->duration * swavgen_config->channels;

    return 0;
}

int set_functions(swavgen_config_t *swavgen_config)
{
    if (swavgen_config->approx == 0) {
        switch (swavgen_config->type) {
            case SINE:
                swavgen_config->eqn = &eqn_sine;
                break;
            case SQUARE:
                swavgen_config->eqn = &eqn_square;
                break;
            case TRIANGLE:
                swavgen_config->eqn = &eqn_triangle;
                break;
            case SAW:
                swavgen_config->eqn = &eqn_saw;
                break;
            case RANDOM:
                swavgen_config->eqn = &eqn_random;
                break;
            default:
                fprintf(stderr, "ERROR: Wave type '%c' not implemented\n", swavgen_config->type);

                return 1;
        }
    } else {
        switch (swavgen_config->type) {
            case SINE:
                swavgen_config->eqn = &eqn_sine;
                break;
            case SQUARE:
                swavgen_config->eqn = &eqn_square_approx;
                break;
            case TRIANGLE:
                swavgen_config->eqn = &eqn_triangle_approx;
                break;
            case SAW:
                swavgen_config->eqn = &eqn_saw_approx;
                break;
            case RANDOM:
                swavgen_config->eqn = &eqn_random;
                break;
            default:
                fprintf(stderr, "ERROR: Wave type '%c' not implemented\n", swavgen_config->type);

                return 1;
        }
    }

    switch (swavgen_config->encoding) {
        case WAVE_FORMAT_PCM:
            swavgen_config->set_header = &set_header_pcm;
            swavgen_config->write = &write_pcm;
            swavgen_config->encode = &encode_pcm;
            break;
        case WAVE_FORMAT_IEEE_FLOAT:
            swavgen_config->set_header = &set_header_ieee_float;
            swavgen_config->write = &write_non_pcm;
            swavgen_config->encode = &encode_ieee_float;
            break;
        case WAVE_FORMAT_ALAW:
            swavgen_config->set_header = &set_header_a_law;
            swavgen_config->write = &write_non_pcm;
            swavgen_config->encode = &encode_companding;
            break;
        case WAVE_FORMAT_MULAW:
            swavgen_config->set_header = &set_header_mu_law;
            swavgen_config->write = &write_non_pcm;
            swavgen_config->encode = &encode_companding;
            break;
        default:
            fprintf(stderr, "ERROR: Encoding '%d' not implemented\n", swavgen_config->encoding);

            return 1;
    }

    if (swavgen_config->extensible) {
        swavgen_config->set_header = &set_header_extensible;
        swavgen_config->write = &write_extensible;
    }

    if (swavgen_config->raw) {
        swavgen_config->write = &write_raw;
    }

    return 0;
}

void wave_generator(swavgen_config_t *swavgen_config, double **samples)
{
    *samples = calloc(swavgen_config->total_number_of_samples, sizeof(double));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        (*samples)[n] = swavgen_config->eqn(swavgen_config, n, (size_t) NULL);
    }
}

static inline double eqn_sine(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    (void) k; // unused

    // a * sine(2pi * f * n / (f_s * ch)
    return swavgen_config->a * sin((2 * M_PI * swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)));
}


static inline double eqn_square(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    (void) k; // unused

    // a * sgn(sine(2pi * f * n / (f_s * ch))
    return swavgen_config->a * (double) sgn(sin(2 * M_PI * swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)));
}

/* Two implementations unsure which one is better */
static inline double eqn_triangle(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    (void) k; // unused

    // (2 * a / pi) * asin(sin(2 * pi * f * n / (f_s * ch)))
    return (2 * swavgen_config->a / M_PI) * asin(sin(2 * M_PI * swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)));
    /* return swavgen_config->a * (4 * fabs(((double)swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) - (int)(((double)swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) + 0.5f )) - 1); */
}

/* Two implementations unsure which one is better */
static inline double eqn_saw(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    (void) k; // unused

    // a * (2 * (( f * n / (f_s * channels)) - (0.5f + ( f * n / (f_s * channels)))));
    return swavgen_config->a * (2 * (((double) swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) - (int) (0.5f + ((double) swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)))));
    /* return swavgen_config->a * (((double)swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) - (int)((double)swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels))); */
}

// TODO: option for seed
static inline double eqn_random(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    (void) swavgen_config; // unused
    (void) n;
    (void) k;

    srand(time(NULL)); // Initialise the random seed based on the current time

    return (2 * (double) rand() / RAND_MAX) - 1;
}

void wave_generator_approx(swavgen_config_t *swavgen_config, double **samples)
{
    *samples = calloc(swavgen_config->total_number_of_samples, sizeof(double));

    for (uint64_t k = 1; k <= swavgen_config->approx; k++) {
        for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
            (*samples)[n] += swavgen_config->eqn(swavgen_config, n, k);
        } 
    }
}

static inline double eqn_square_approx(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    return swavgen_config->a * sin(2 * M_PI * (2 * k + 1) * swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) / (2 * k + 1);
}

static inline double eqn_triangle_approx(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    return swavgen_config->a * 8 * pow(-1, k) * sin(2 * M_PI * (2 * k + 1) * swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) / pow((2 * k + 1) * M_PI, 2);
}

static inline double eqn_saw_approx(swavgen_config_t *swavgen_config, size_t n, size_t k)
{
    return -2 * swavgen_config->a * pow(-1, k) * sin(2 * M_PI * k * swavgen_config->f * n / (swavgen_config->f_s * swavgen_config->channels)) / (k * M_PI);
    //FIX: Encoding causes some samples to flip around, PCM encoding expects values of -1 to 1. Use float if that is not desired, but higher harmonics fix the issue, or amplitude = 0.5.
}

static inline void limit(double **samples, size_t N)
{
    for (size_t n = 0; n < N; n++) {
        if ((*samples)[n] > 1.0f) {
            (*samples)[n] = 1.0f;
        }

        if ((*samples)[n] < -1.0f) {
            (*samples)[n] = -1.0f;
        }
    }
}

static inline int8_t sgn(double x)
{
    return x >= 0 ? 1 : -1;
}

int fwrite_data(FILE *file, void *encoded_samples, swavgen_config_t *swavgen_config)
{
    if (swavgen_config->bytes_per_sample == 3) {
        int32_t val;

        for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
            val = ((int32_t*) encoded_samples)[n];
            CHECK_WRITE(fwrite(&val, 3, 1, file), 1);
        }
    } else {
        CHECK_WRITE(fwrite(encoded_samples, swavgen_config->total_number_of_samples * swavgen_config->bytes_per_sample * swavgen_config->channels, 1, file), 1);
    }

    return 0;
}

DEFINE_CONVERTER_PCM_SIGNED(8)  // convert_double_to_pcm_8bit_signed()
DEFINE_CONVERTER_PCM_SIGNED(16) // convert_double_to_pcm_16bit_signed()
DEFINE_CONVERTER_PCM_SIGNED(32) // convert_double_to_pcm_32bit_signed()

DEFINE_CONVERTER_PCM_UNSIGNED(8)  // convert_double_to_pcm_8bit_unsigned()
DEFINE_CONVERTER_PCM_UNSIGNED(16) // convert_double_to_pcm_16bit_unsigned()
DEFINE_CONVERTER_PCM_UNSIGNED(32) // convert_double_to_pcm_32bit_unsigned()

/* Different from the rest due to actual variable type and not needing to account for overflow */
int32_t convert_double_to_pcm_24bit_signed(double sample)
{
    if (sample >= 0) {
        return INT24_MAX * sample;
    } else {
        return INT24_MIN * sample;
    }
}

uint32_t convert_double_to_pcm_24bit_unsigned(double sample)
{
    if (sample >= 0) {
        return ((UINT24_MAX - 1) * 0.5 * sample) + (UINT24_MAX + 1) * 0.5;
    } else {
        return ((UINT24_MAX - 1) * 0.5 * sample) + (UINT24_MAX - 1) * 0.5;
    }
}

void set_header_pcm(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    (void) fact_chunk;

    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 16;
    fmt_chunk->wFormatTag = swavgen_config->encoding;
    fmt_chunk->nChannels = swavgen_config->channels;
    fmt_chunk->nSamplesPerSec = swavgen_config->f_s;
    fmt_chunk->nAvgBytesPerSec = swavgen_config->f_s * swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->nBlockAlign = swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * swavgen_config->bytes_per_sample;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = swavgen_config->bytes_per_sample * swavgen_config->total_number_of_samples;

    /* Check if padding is necessary */
    if (data_chunk->chunk_size % 2 != 0) {
        swavgen_config->padding = 1;
    }
}

int encode_pcm(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    switch (swavgen_config->representation) {
        case SIGNED:

            switch (swavgen_config->bytes_per_sample) {
                case 1:
                    encode_pcm_8bit_signed(samples, encoded_samples, swavgen_config);
                    break;
                case 2:
                    encode_pcm_16bit_signed(samples, encoded_samples, swavgen_config);
                    break;
                case 3:
                    encode_pcm_24bit_signed(samples, encoded_samples, swavgen_config);
                    break;
                case 4:
                    encode_pcm_32bit_signed(samples, encoded_samples, swavgen_config);
                    break;
                default:
                    fprintf(stderr, "ERROR: Sample bits must be 8, 16, 24, or 32 for PCM. Please specify with '-l' or '--sample-length'\n");

                    return 1;
            }

            break;
        case UNSIGNED:

            switch (swavgen_config->bytes_per_sample) {
                case 1:
                    encode_pcm_8bit_unsigned(samples, encoded_samples, swavgen_config);
                    break;
                case 2:
                    encode_pcm_16bit_unsigned(samples, encoded_samples, swavgen_config);
                    break;
                case 3:
                    encode_pcm_24bit_unsigned(samples, encoded_samples, swavgen_config);
                    break;
                case 4:
                    encode_pcm_32bit_unsigned(samples, encoded_samples, swavgen_config);
                    break;
                default:
                    fprintf(stderr, "ERROR: Sample bits must be 8, 16, 24, or 32 for PCM. Please specify with '-l' or '--sample-length'\n");

                    return 1;
            }

            break;
        default:
            fprintf(stderr, "ERROR: Representation not implemented. Please specify either 'signed' or 'unsigned' with '-r' or '--representation'\n");

            return 1;
    }

    return 0;
}

DEFINE_ENCODER_PCM_SIGNED(8)  // encode_pcm_8bit_signed()
DEFINE_ENCODER_PCM_SIGNED(16) // encode_pcm_16bit_signed()
DEFINE_ENCODER_PCM_SIGNED(32) // encode_pcm_32bit_signed() 
                           
DEFINE_ENCODER_PCM_UNSIGNED(8)  // encode_pcm_8bit_unsigned()
DEFINE_ENCODER_PCM_UNSIGNED(16) // encode_pcm_16bit_unsigned()
DEFINE_ENCODER_PCM_UNSIGNED(32) // encode_pcm_32bit_unsigned()
                           
void encode_pcm_24bit_signed(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    *encoded_samples = (int32_t*) calloc(swavgen_config->total_number_of_samples, sizeof(int32_t));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        ((int32_t*) *encoded_samples)[n] = convert_double_to_pcm_24bit_signed(samples[n]);
    }
}

void encode_pcm_24bit_unsigned(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    *encoded_samples = (uint32_t*) calloc(swavgen_config->total_number_of_samples, sizeof(uint32_t));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        ((uint32_t*) *encoded_samples)[n] = convert_double_to_pcm_24bit_unsigned(samples[n]);
    }
}

void set_header_ieee_float(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 18;
    fmt_chunk->wFormatTag = swavgen_config->encoding;
    fmt_chunk->nChannels = swavgen_config->channels;
    fmt_chunk->nSamplesPerSec = swavgen_config->f_s;
    fmt_chunk->nAvgBytesPerSec = swavgen_config->f_s * swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->nBlockAlign = swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * swavgen_config->bytes_per_sample;
    fmt_chunk->cbSize = 0;

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = swavgen_config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = swavgen_config->bytes_per_sample * swavgen_config->total_number_of_samples;

    /* Check if padding is necessary */
    if (data_chunk->chunk_size % 2 != 0) {
        swavgen_config->padding = 1;
    }
}

int encode_ieee_float(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    switch (swavgen_config->bytes_per_sample) {
        case 4:
            encode_ieee_float_32bit(samples, encoded_samples, swavgen_config);
            break;
        case 8:
            encode_ieee_float_64bit(samples, encoded_samples, swavgen_config);
            break;
        default:
            fprintf(stderr, "ERROR: Sample bits must be 32 or 64 for float format. Please specify with '-l' or '--sample-length'\n");

            return 1;
    }

    return 0;
}

void encode_ieee_float_32bit(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    *encoded_samples = (float*) calloc(swavgen_config->total_number_of_samples, sizeof(float));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        ((float*) *encoded_samples)[n] = (float) samples[n];
    }
}

void encode_ieee_float_64bit(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    *encoded_samples = (double*) calloc(swavgen_config->total_number_of_samples, sizeof(double));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        ((double*) *encoded_samples)[n] = samples[n];
    }
}

void set_header_a_law(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 18;
    fmt_chunk->wFormatTag = swavgen_config->encoding;
    fmt_chunk->nChannels = swavgen_config->channels;
    fmt_chunk->nSamplesPerSec = swavgen_config->f_s;
    fmt_chunk->nAvgBytesPerSec = swavgen_config->f_s * swavgen_config->channels * swavgen_config->bytes_per_sample; // 8 bit data
    fmt_chunk->nBlockAlign = swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * swavgen_config->bytes_per_sample;
    fmt_chunk->cbSize = 0;

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = swavgen_config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = swavgen_config->bytes_per_sample * swavgen_config->total_number_of_samples;

    /* Check if padding is necessary */
    if (data_chunk->chunk_size % 2 != 0) {
        swavgen_config->padding = 1;
    }
}

int8_t convert_pcm_16bit_signed_to_a_law(int16_t x)
{
    int16_t ix, exp;
    int8_t out;

    ix = x < 0          /* 0 <= ix < 2048 */
        ? (~x) >> 4       /* 1's complement for negative values */
        : (x) >> 4;

    /* Do more, if exponent > 0 */
    if (ix > 15) {              /* exponent=0 for ix <= 15 */
        exp = 1;                 /* first step: */

        while (ix > 16 + 15) {    /* find mantissa and exponent */
            ix >>= 1;
            exp++;
        }

        ix -= 16;                 /* second step: remove leading '1' */

        ix += exp << 4;          /* now compute encoded value */
    }

    if (x >= 0)
        ix |= (0x0080);           /* add sign bit */

    out = ix ^ (0x0055);  /* toggle even bits */

    return out;
}

void encode_a_law(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    int16_t pcm_sample;
    *encoded_samples = (int8_t*) calloc(swavgen_config->total_number_of_samples, sizeof(int8_t));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        pcm_sample = convert_double_to_pcm_16bit_signed(samples[n]);
        ((int8_t*) *encoded_samples)[n] = convert_pcm_16bit_signed_to_a_law(pcm_sample);
    }
}

void set_header_mu_law(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{

    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 18;
    fmt_chunk->wFormatTag = swavgen_config->encoding;
    fmt_chunk->nChannels = swavgen_config->channels;
    fmt_chunk->nSamplesPerSec = swavgen_config->f_s;
    fmt_chunk->nAvgBytesPerSec = swavgen_config->f_s * swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->nBlockAlign = swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * swavgen_config->bytes_per_sample;
    fmt_chunk->cbSize = 0;

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = swavgen_config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = swavgen_config->bytes_per_sample * swavgen_config->total_number_of_samples;

    /* Check if padding is necessary */
    if (data_chunk->chunk_size % 2 != 0) {
        swavgen_config->padding = 1;
    }
}

int8_t convert_pcm_16bit_signed_to_mu_law(int16_t x)
{
    int16_t segment;                  /* segment (Table 2/G711, column 1) */
    int16_t out;
    int16_t low_nibble, high_nibble;  /* low/high nibble of log companded sample */

    /* Change from 14 bit left justified to 14 bit right justified.
     * Compute absolute value; adjust for easy processing */

    /* Compute 1's complement */
    short absval = x < 0 ? ((~x) >> 2) + 33 : (x >> 2) + 33; /* Absolute value */
    /* 33 is the difference value between the thresholds for A-law and u-law. */

    if (absval > (0x1FFF))       /* limit to < 8192 */
        absval = (0x1FFF);

    /* Determination of sample's segment */
    int16_t temp = absval >> 6;
    segment = 1;

    while (temp != 0) {
        segment++;
        temp >>= 1;
    }

    /* Mounting the high-nibble of the log-PCM sample */
    high_nibble = (0x0008) - segment;

    /* Mounting the low-nibble of the log PCM sample. Right shift of mantissa and masking away the leading '1' */
    low_nibble = (absval >> segment) & (0x000F);
    low_nibble = (0x000F) - low_nibble;

    /* Joining the high-nibble and the low-nibble of the log PCM sample */
    out = (high_nibble << 4) | low_nibble;

    /* Add sign bit */
    if (x >= 0)
        out = out | (0x0080);

    return out;
}

void encode_mu_law(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    int16_t pcm_sample;
    *encoded_samples = (int8_t*) calloc(swavgen_config->total_number_of_samples, sizeof(int8_t));

    for (size_t n = 0; n < swavgen_config->total_number_of_samples; n++) {
        pcm_sample = convert_double_to_pcm_16bit_signed(samples[n]);
        ((int8_t*) *encoded_samples)[n] = convert_pcm_16bit_signed_to_mu_law(pcm_sample);
    }
}

int encode_companding(double *samples, void **encoded_samples, swavgen_config_t *swavgen_config)
{
    switch (swavgen_config->encoding) {
        case WAVE_FORMAT_ALAW:
            encode_a_law(samples, encoded_samples, swavgen_config);
            break;
        case WAVE_FORMAT_MULAW:
            encode_mu_law(samples, encoded_samples, swavgen_config);
            break;
        default:
            return 1;
    }

    if (swavgen_config->bytes_per_sample != 1) {
        fprintf(stdout, "Program defaulted to 8 sample bits. No other option available for A-law/Mu-law\n");
        swavgen_config->bytes_per_sample = 1;
    }

    return 0;
}

void set_header_extensible(swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* RIFF Chunk */
    memcpy(riff_chunk->chunkID, "RIFF", 4);
    memcpy(riff_chunk->waveID, "WAVE", 4);

    /* Format Chunk */
    memcpy(fmt_chunk->chunkID, "fmt ", 4);
    fmt_chunk->chunk_size = 40;
    fmt_chunk->wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    fmt_chunk->nChannels = swavgen_config->channels;
    fmt_chunk->nSamplesPerSec = swavgen_config->f_s;
    fmt_chunk->nAvgBytesPerSec = swavgen_config->f_s * swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->nBlockAlign = swavgen_config->channels * swavgen_config->bytes_per_sample;
    fmt_chunk->wBitsPerSample = 8 * swavgen_config->bytes_per_sample;
    fmt_chunk->cbSize = 22;
    fmt_chunk->wValidBitsPerSample = swavgen_config->valid_bits;
    fmt_chunk->dwChannelMask = swavgen_config->channel_mask; // from 0 to 4 294 967 295
    memcpy(fmt_chunk->SubFormat, "xx\x00\x00\x00\x00\x10\x00\x80\x00\x00\xAA\x00\x38\x9B\x71", 16); // xx gets replaced with the next line.
    memcpy(fmt_chunk->SubFormat, &swavgen_config->encoding, 2);

    /* Fact Chunk */
    memcpy(fact_chunk->chunkID, "fact", 4);
    fact_chunk->chunk_size = 4;
    fact_chunk->dwSampleLength = swavgen_config->total_number_of_samples;

    /* Data Chunk */
    memcpy(data_chunk->chunkID, "data", 4);
    data_chunk->chunk_size = swavgen_config->bytes_per_sample * swavgen_config->total_number_of_samples;

    /* Check if padding is necessary */
    if (data_chunk->chunk_size % 2 != 0) {
        swavgen_config->padding = 1;
    }
}

int write_pcm(FILE *file, void *encoded_samples, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    (void) fact_chunk;

    /* Calculating the unused format chunk members to fix the effect of padding */
    size_t unused_fmt_chunk = sizeof(fmt_chunk->cbSize) + sizeof(fmt_chunk->wValidBitsPerSample) + sizeof(fmt_chunk->dwChannelMask) + sizeof(fmt_chunk->SubFormat);

    size_t used_fmt_chunk = sizeof(*fmt_chunk) - unused_fmt_chunk;

    riff_chunk->chunk_size = sizeof(riff_chunk->waveID) + used_fmt_chunk + sizeof(*data_chunk) + (swavgen_config->total_number_of_samples * swavgen_config->bytes_per_sample * swavgen_config->channels) + swavgen_config->padding;

    CHECK_WRITE(fwrite(riff_chunk, sizeof(riff_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(fmt_chunk,  used_fmt_chunk,  1, file), 1);
    CHECK_WRITE(fwrite(data_chunk, sizeof(data_chunk_t), 1, file), 1);
    CHECK_RET(fwrite_data(file, encoded_samples, swavgen_config));

    /* Padding added based on if the data chunk size is odd or even */
    if (swavgen_config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    return 0;
}

int write_non_pcm(FILE *file, void *encoded_samples, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    /* Calculating the unused format chunk members to fix the effect of padding */
    size_t unused_fmt_chunk = sizeof(fmt_chunk->wValidBitsPerSample) + sizeof(fmt_chunk->dwChannelMask) + sizeof(fmt_chunk->SubFormat);

    size_t used_fmt_chunk = sizeof(*fmt_chunk) - unused_fmt_chunk;

    riff_chunk->chunk_size = sizeof(riff_chunk->waveID) + used_fmt_chunk + sizeof(*fact_chunk) + sizeof(*data_chunk) + (swavgen_config->total_number_of_samples * swavgen_config->bytes_per_sample * swavgen_config->channels) + swavgen_config->padding;

    CHECK_WRITE(fwrite(riff_chunk, sizeof(riff_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(fmt_chunk,  used_fmt_chunk,  1, file), 1);
    CHECK_WRITE(fwrite(fact_chunk, sizeof(fact_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(data_chunk, sizeof(data_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(encoded_samples, swavgen_config->total_number_of_samples * swavgen_config->bytes_per_sample * swavgen_config->channels, 1, file), 1);

    /* Padding added based on if the data chunk size is odd or even */
    if (swavgen_config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    return 0;
}

int write_extensible(FILE *file, void *encoded_samples, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    riff_chunk->chunk_size = sizeof(riff_chunk->waveID) + sizeof(*fmt_chunk) + sizeof(*fact_chunk) + sizeof(*data_chunk) + (swavgen_config->total_number_of_samples * swavgen_config->bytes_per_sample * swavgen_config->channels) + swavgen_config->padding;

    CHECK_WRITE(fwrite(riff_chunk, sizeof(riff_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(fmt_chunk,  sizeof(fmt_chunk_t),  1, file), 1);
    CHECK_WRITE(fwrite(fact_chunk, sizeof(fact_chunk_t), 1, file), 1);
    CHECK_WRITE(fwrite(data_chunk, sizeof(data_chunk_t), 1, file), 1);
    CHECK_RET(fwrite_data(file, encoded_samples, swavgen_config));

    /* Padding added based on if the data chunk size is odd or even */
    if (swavgen_config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    return 0;
}

int write_raw(FILE *file, void *encoded_samples, swavgen_config_t *swavgen_config, riff_chunk_t *riff_chunk, fmt_chunk_t *fmt_chunk, fact_chunk_t* fact_chunk, data_chunk_t* data_chunk)
{
    (void) riff_chunk;
    (void) fmt_chunk;
    (void) fact_chunk;
    (void) data_chunk;

    CHECK_RET(fwrite_data(file, encoded_samples, swavgen_config));

    /* Padding added based on if the data chunk size is odd or even */
    if (swavgen_config->padding) {
        uint8_t padding = 0;
        CHECK_WRITE(fwrite(&padding, sizeof(padding), 1, file), 1);
    }

    return 0;
}

DEFINE_GETSTR(wave_type, WAVE_TYPES_LEN)            // get_wave_typestr()
DEFINE_GETSTR(encoding, ENCODINGS_LEN)              // get_encodingstr()
DEFINE_GETSTR(representation, REPRESENTATIONS_LEN)  // get_representationstr()
DEFINE_GETSTR(note, NOTES_LEN)                      // get_notestr()

void output_file_details(swavgen_config_t *swavgen_config)
{
    printf("\n");

    printf("File Name:\t%s\n"
           "Wave Type:\t%s\n"
           "Size:\t\t%llu\t[Bytes]\n"
           "Duration:\t%.4f\t[s]\n"
           "Encoding:\t%s\n"
           "Sampling Freq.:\t%u\t[Hz]\n"
           "Tone Freq.:\t%.3f\t[Hz]\n"
           "Wave Period:\t%.4f\t[ms]\n"
           "Total Samples:\t%llu\n"
           "Channels:\t%d\n"
           "Sample Length:\t%d\t[bits]\n",
           swavgen_config->file_name,
           get_wave_typestr(&swavgen_config->type),
           swavgen_config->size,
           swavgen_config->duration,
           get_encodingstr(&swavgen_config->encoding),
           swavgen_config->f_s,
           swavgen_config->f,
           swavgen_config->T,
           swavgen_config->total_number_of_samples,
           swavgen_config->channels,
           swavgen_config->bytes_per_sample * 8);

    printf(swavgen_config->encoding == WAVE_FORMAT_PCM ? 
           "Representation:\t%s\n" : "\r",
           get_representationstr(&swavgen_config->representation));

    printf(swavgen_config->note != 0.0f ? 
           "Music Note:\t%s\n" : "\r",
           get_notestr(&swavgen_config->note));

    // printf(swavgen_config->extensible == 1 ?
    //        "Channel Mask:\t%s\n" : "\r",
    //        swavgen_config->channel_mask_str);

    if (swavgen_config->representation == UNSIGNED && swavgen_config->bytes_per_sample != 1) {
        printf("WARNING: Unsigned %d-bit PCM isn't supported by the WAVE format but sure here you go\n", swavgen_config->bytes_per_sample * 8);
    }

    printf("\n");
}

char *get_strftime_string(char *str)
{
    time_t time_since_epoch = time(NULL);
    struct tm* tm = localtime(&time_since_epoch);
    static char s[7];
    strftime(s, sizeof(s), str, tm);

    return s;
}

//"%d%m%y" 
//"%H%M%S"

int output_help()
{
    printf("\n"
            "General usage,\n"
            "'swavgen <Wave Type> [<Options>]', with an ability to choose between 'sine', 'square', 'triangle', 'saw' wave types. Use 'random' for some random white noise\n"
            "Available options are,\n"
            "\t-e,\t--encoding <Encoding>\t\t\t= Encoding used for sampled data. Available encodings are 'IEEE-float' (64/32-bit), 'PCM' (signed/unsigned 8/16/24/32-bit), 'A-law', and 'Mu-law'\n"
            "\t-f,\t--frequency <Frequency [Hz]>\t\t= Input the wave frequency in Hertz\n"
            "\t-T,\t--period <Time [s]>\t\t\t= Input the wave period in seconds\n"
            "\t-s,\t--sampling-frequency <Frequency [Hz]>\t= Wave sampling frequency in Hertz\n"
            "\t-d,\t--duration <Time [s]>\t\t\t= Wave duration in seconds\n"
            "\t-n,\t--total-samples <Samples>\t\t= Wave total samples. Gets calculated in the tool with sampling frequency, duaration, and channels. Specifying any of those three options and also specifying the total samples can lead to issues\n"
            "\t-a,\t--amplitude <Amplitude>\t\t\t= Wave amplitude. Affects the amplitude of the generated wave before encoding, therefore it can have some strange effects in the encodings that expect values of -1 to +1\n"
            "\t-l,\t--sample-length <Length [bits]>\t\t= Encoded wave sample length in bits. Must be divisible by 8\n"
            "\t-r,\t--representation <Representation>\t= Choose between 'signed' and 'unsigned' PCM encoding\n"
            "\t-c,\t--channels <Channels>\t\t\t= Choose the number of channels to be created\n"
            "\t-o,\t--output <File Name>\t\t\t= Specify the output file name\n"
            "\t-x,\t--extensible\t\t\t\t= Enable the extensible format type for WAV. Mandatory when specifying a channel mask or valid bits but otherwise only necessary for some media players\n"
            "\t-q,\t--quiet\t\t\t\t\t= Silence output. Errors are still shown\n"
            "\t-v,\t--valid-bits <Valid Bits [bits]>\t= Valid bits in the sample. Doesn't seem to do anything and is purely informational. Must be less than the sample length\n"
            "\t-m,\t--channel-mask <Channel Mask Code>\t= Specify the channel mask to be used for panning. The number of speaker locations specified should be the same as the number of channels. For example with '-c 2' an option of '-m FR,FL' should be used. All channel mask options are listed below, and should be separated with a comma, dash, or dot\n"
            "\t\t--raw\t\t\t\t\t= Output the data with no header information. Useful for only getting the data of the generated wave\n"
            "\t\t--limit\t\t\t\t\t= Enable limiting so that the generated wave is limited from -1 to +1 prior to encoding\n"
            "\t-b,\t--approx <Number of Waves>\t\t= Specify the using an amount of approximated waves using additive synthesis instead of pure digitally created waves\n"
            "\t\t--output-name-format <Format>\t= Specify the format of the output file name. Choose between 'date/time', 'properties', and 'custom'. Defaults to 'properties'. To use the 'custom' output format, specify with '--output-name-format custom:<SPECIFIERS>'. Separete any of the following specifiers with '-' to create a custom naming format, 'swavgen', 'output', 'type', 'frequency', 'sampling', 'representation', 'encoding', 'length', 'duration', 'channels', 'note', 'mask', 'date', and 'time'\n"
            );

    printf("\n\t\t\tCHANNEL MASK CODES\n"
            "\t\tFront Left\t\tFL\n"
            "\t\tFront Right\t\tFR\n"
            "\t\tFront Centre\t\tFC\n"
            "\t\tLow Frequency\t\tLF\n"
            "\t\tBack Left\t\tBL\n"
            "\t\tBack Right\t\tBR\n"
            "\t\tFront Left Of Centre\tFLOC\n"
            "\t\tFront Right Of Centre\tFROC\n"
            "\t\tBack Centre\t\tBC\n"
            "\t\tSide Left\t\tSL\n"
            "\t\tSide Right\t\tSR\n"
            "\t\tTop Center\t\tTC\n"
            "\t\tTop Front Left\t\tTFL\n"
            "\t\tTop Front Center\tTFC\n"
            "\t\tTop Front Right\t\tTFR\n"
            "\t\tTop Back Left\t\tTBL\n"
            "\t\tTop Back Center\t\tTBC\n"
            "\t\tTop Back Right\t\tTBR\n"
            "\t\tSpeaker Reserved\tSPR\n"
            "\nNotes: Experimentally it was found that combinations from FL to SR work with headphones, therefore a max of 11 channels can be used with a channel mask. Also, channel mask does not affect the number of channels, but if using a channel mask of TC and above, the channels covered by the TC< channel masks will not be played, even though the data is there. Swavgen has not been used on other speaker systems so it is unknown if this changes depending on what the generated wave is played\n");

    printf("\n\t\t\tCONVERSION HELPERS\n"
            "\t\t--convert-double-to-PCM-8bit-signed <Value>\n"
            "\t\t--convert-double-to-PCM-16bit-signed <Value>\n"
            "\t\t--convert-double-to-PCM-24bit-signed <Value>\n"
            "\t\t--convert-double-to-PCM-32bit-signed <Value>\n"
            "\t\t--convert-double-to-PCM-8bit-unsigned <Value>\n"
            "\t\t--convert-double-to-PCM-16bit-unsigned <Value>\n"
            "\t\t--convert-double-to-PCM-24bit-unsigned <Value>\n"
            "\t\t--convert-double-to-PCM-32bit-unsigned <Value>\n"
            "\t\nNote: <Value> must be between +1 and -1."
            "\n"
            "\t\t--convert-PCM-16bit-signed-to-A-law <Value>\n"
            "\t\t--convert-PCM-16bit-signed-to-Mu-law <Value>\n"
            "\t\nNote: <Value> must be between %hd and %hd\n",
            INT16_MAX, INT16_MIN);

    return 0;
}

// V2
// TODO: X macros in header file and also copy chipiti example for notes
//       convert
//       output

// fgen: do i need name generators?
//       have a default swavgen.wav but if any option is specified
//       then append it to the file name automatically
//       
//       or have a scheme where something like -o swavgen:f:d.wav
//       where : signifies a format specifier. This could be the
//       same as the getopt string!
//
//       have output file in the struct

// TODO: Implement more formats like IMA ADPCM, GSM, etc.
// TODO: Add tool details to the generated .wav file.
// TODO: Add phase shift option. 
// TODO: Add valid bits, approx., raw, and limit inputs to output file details

int main(int argc, char **argv)
{
    swavgen_config_t swavgen_config = init_config();
    riff_chunk_t riff_chunk = {0};
    fmt_chunk_t fmt_chunk = {0};
    fact_chunk_t fact_chunk = {0};
    data_chunk_t data_chunk = {0};

    CHECK_ERR(get_options(argc, argv, &swavgen_config));

    /* Set the various function pointers */
    CHECK_ERR(set_functions(&swavgen_config));

    /* Prepare the chunks based on the encoding */
    swavgen_config.set_header(
            &swavgen_config,
            &riff_chunk,
            &fmt_chunk,
            &fact_chunk,
            &data_chunk);

    /* Create the wave */
    double *samples = NULL;

    if (!swavgen_config.approx) {
        wave_generator(&swavgen_config, &samples);
    } else {
        wave_generator_approx(&swavgen_config, &samples);
    }

    /* Limit soundwave from 1 to -1 */
    if (swavgen_config.limit) {
        limit(&samples, swavgen_config.total_number_of_samples);
    }

    /* Encode the samples */
    void *encoded_samples = NULL;
    CHECK_ERR(swavgen_config.encode(samples, &encoded_samples, &swavgen_config));

    /* Generate the output file name */
    // swavgen_config.fgen(&swavgen_config);

    // FILE *file = fopen(swavgen_config.file_name, "wb");
    FILE *file = fopen("swavgen.wav", "wb");
    if (!(file)) {
        fprintf(stderr, "ERROR: Could not open file for writing\n");

        return 1;
    }

    /* Output the chunks */
    CHECK_ERR(swavgen_config.write(
                file,
                encoded_samples,
                &swavgen_config,
                &riff_chunk,
                &fmt_chunk,
                &fact_chunk,
                &data_chunk)
            );

    /* Final file size */
    swavgen_config.size = riff_chunk.chunk_size + sizeof(riff_chunk.chunkID);

    // TODO: maybe have quiet be global so it can silence everything?
    if (!swavgen_config.quiet) {
        output_file_details(&swavgen_config);
    }

    free(samples);
    free(encoded_samples);
    fclose(file);

    return 0;
}
