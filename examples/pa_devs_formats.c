/** @file pa_devs_formats.c
    @brief Modified version of pa_devs.c that tests all sample formats
    @author Modified to test all formats
*/

#include <stdio.h>
#include <math.h>
#include "portaudio.h"

#ifdef WIN32
#include <windows.h>
#if PA_USE_ASIO
#include "pa_asio.h"
#endif
#include "pa_win_wasapi.h"
#endif

/*******************************************************************/
static void PrintSupportedFormats(
        const PaDeviceInfo *deviceInfo,
        int deviceIndex,
        int isInput )
{
    PaStreamParameters params;
    PaError err;
    
    // Test all available sample formats
    PaSampleFormat formats[] = {
        paFloat32,
        paInt32, 
        paInt24,
        paInt16,
        paInt8,
        paUInt8
    };
    
    const char* formatNames[] = {
        "paFloat32 (32-bit float)",
        "paInt32   (32-bit int)",
        "paInt24   (24-bit int)", 
        "paInt16   (16-bit int)",
        "paInt8    (8-bit int)",
        "paUInt8   (8-bit unsigned int)"
    };
    
    params.device = deviceIndex;
    params.channelCount = isInput ? deviceInfo->maxInputChannels : deviceInfo->maxOutputChannels;
    params.suggestedLatency = 0;
    
#ifdef WIN32
    // Set up WASAPI exclusive mode settings to get native format support
    PaWasapiStreamInfo wasapiInfo;
    wasapiInfo.size = sizeof(PaWasapiStreamInfo);
    wasapiInfo.hostApiType = paWASAPI;
    wasapiInfo.version = 1;
    wasapiInfo.flags = paWinWasapiExclusive | paWinWasapiAutoConvert;
    
    // Check if this is a WASAPI device
    const PaHostApiInfo *hostApiInfo = Pa_GetHostApiInfo(deviceInfo->hostApi);
    int isWasapi = 0;
    if (hostApiInfo && hostApiInfo->type == paWASAPI) {
        isWasapi = 1;
        params.hostApiSpecificStreamInfo = &wasapiInfo;
    } else {
        params.hostApiSpecificStreamInfo = NULL;
    }
#else
    params.hostApiSpecificStreamInfo = NULL;
    int isWasapi = 0;
#endif
    
    if (params.channelCount == 0) return;
    
    // Test shared mode and exclusive mode with/without explicit format flag
    const char* testModes[] = {"SHARED MODE", "EXCLUSIVE MODE (with explicit format)", "EXCLUSIVE MODE (without explicit format - like Python)"};
    int numModes = isWasapi ? 3 : 1;

    for (int mode = 0; mode < numModes; mode++) {
        printf("Supported sample formats for %s (%d channels) - %s:\n", 
               isInput ? "input" : "output", params.channelCount, testModes[mode]);
        
#ifdef WIN32
        if (mode == 0) {
            // Shared mode - no host API specific info
            params.hostApiSpecificStreamInfo = NULL;
        } else if (mode == 1) {
            // Exclusive mode - NO autoconvert, explicit format, redirect processor
            wasapiInfo.flags = paWinWasapiExclusive | 
                              paWinWasapiExplicitSampleFormat | 
                              paWinWasapiRedirectHostProcessor;
            params.hostApiSpecificStreamInfo = &wasapiInfo;
        } else if (mode == 2) {
            // Exclusive mode WITHOUT paWinWasapiExplicitSampleFormat (like Python)
            wasapiInfo.flags = paWinWasapiExclusive | 
                              paWinWasapiRedirectHostProcessor;
            params.hostApiSpecificStreamInfo = &wasapiInfo;
        }
#endif
        
        for (int i = 0; i < 6; i++) {
            params.sampleFormat = formats[i];
            
            err = Pa_IsFormatSupported(
                isInput ? &params : NULL,
                isInput ? NULL : &params,
                48000.0  // Test at 48kHz
            );
            
            if (err == paFormatIsSupported) {
                printf("  + %s - SUPPORTED\n", formatNames[i]);
            } else {
                printf("  - %s - NOT SUPPORTED (error: %s)\n", formatNames[i], Pa_GetErrorText(err));
            }
        }
        printf("\n");
    }
}

/*******************************************************************/
int main(void)
{
    int     i, numDevices, defaultDisplayed;
    const   PaDeviceInfo *deviceInfo;
    PaError err;

    err = Pa_Initialize();
    if( err != paNoError )
    {
        printf( "ERROR: Pa_Initialize returned 0x%x\n", err );
        goto error;
    }

    printf( "PortAudio version: 0x%08X\n", Pa_GetVersion() );
    printf( "Version text: '%s'\n", Pa_GetVersionInfo()->versionText );

    numDevices = Pa_GetDeviceCount();
    if( numDevices < 0 )
    {
        printf( "ERROR: Pa_GetDeviceCount returned 0x%x\n", numDevices );
        err = numDevices;
        goto error;
    }

    printf( "Number of devices = %d\n", numDevices );
    for( i=0; i<numDevices; i++ )
    {
        deviceInfo = Pa_GetDeviceInfo( i );
        
        // Only show our device of interest
        if (strstr(deviceInfo->name, "IRQProduct") == NULL) {
            continue;
        }
        
        printf( "--------------------------------------- device #%d\n", i );

        /* Mark global and API specific default devices */
        defaultDisplayed = 0;
        if( i == Pa_GetDefaultInputDevice() )
        {
            printf( "[ Default Input" );
            defaultDisplayed = 1;
        }
        else if( i == Pa_GetHostApiInfo( deviceInfo->hostApi )->defaultInputDevice )
        {
            const PaHostApiInfo *hostInfo = Pa_GetHostApiInfo( deviceInfo->hostApi );
            printf( "[ Default %s Input", hostInfo->name );
            defaultDisplayed = 1;
        }

        if( i == Pa_GetDefaultOutputDevice() )
        {
            printf( (defaultDisplayed ? "," : "[") );
            printf( " Default Output" );
            defaultDisplayed = 1;
        }
        else if( i == Pa_GetHostApiInfo( deviceInfo->hostApi )->defaultOutputDevice )
        {
            const PaHostApiInfo *hostInfo = Pa_GetHostApiInfo( deviceInfo->hostApi );
            printf( (defaultDisplayed ? "," : "[") );
            printf( " Default %s Output", hostInfo->name );
            defaultDisplayed = 1;
        }

        if( defaultDisplayed )
            printf( " ]\n" );

        /* print device info fields */
#ifdef WIN32
        {   /* Use wide char on windows, so we can show UTF-8 encoded device names */
            wchar_t wideName[MAX_PATH];
            MultiByteToWideChar(CP_UTF8, 0, deviceInfo->name, -1, wideName, MAX_PATH-1);
            wprintf( L"Name                        = %s\n", wideName );
        }
#else
        printf( "Name                        = %s\n", deviceInfo->name );
#endif
        printf( "Host API                    = %s\n",  Pa_GetHostApiInfo( deviceInfo->hostApi )->name );
        printf( "Max inputs = %d", deviceInfo->maxInputChannels  );
        printf( ", Max outputs = %d\n", deviceInfo->maxOutputChannels  );

        printf( "Default sample rate         = %8.2f\n", deviceInfo->defaultSampleRate );

        // Test all sample formats for input
        if (deviceInfo->maxInputChannels > 0) {
            PrintSupportedFormats(deviceInfo, i, 1);
        }
        
        // Test all sample formats for output  
        if (deviceInfo->maxOutputChannels > 0) {
            PrintSupportedFormats(deviceInfo, i, 0);
        }
    }

    Pa_Terminate();

    printf("----------------------------------------------\n");
    return 0;

error:
    Pa_Terminate();
    fprintf( stderr, "Error number: %d\n", err );
    fprintf( stderr, "Error message: %s\n", Pa_GetErrorText( err ) );
    return err;
}