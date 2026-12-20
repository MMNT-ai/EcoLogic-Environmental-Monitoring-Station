// Auto-generated 6-horizon temperature regressor from weather_processed.csv.
// Model: Linear Regression
// Chronological hold-out metrics: MAE=1.780770 C, RMSE=2.749062 C, R2=0.922055.
// FEATURE CONTRACT: pass features in exactly this order; names are exported below.
// HOST metrics do not guarantee accuracy on ESP32 readings. Validate on time-aligned sensor data.
#pragma once
#define TEMPERATURE_FORECAST_FEATURE_COUNT 16
#define TEMPERATURE_FORECAST_HORIZONS 6
static const char* const TEMPERATURE_FORECAST_FEATURE_NAMES[TEMPERATURE_FORECAST_FEATURE_COUNT] = {
    "temperature_lag_0",
    "temperature_lag_1",
    "temperature_lag_2",
    "temperature_lag_3",
    "temperature_lag_4",
    "temperature_lag_5",
    "humidity_lag_0",
    "humidity_lag_1",
    "humidity_lag_2",
    "humidity_lag_3",
    "humidity_lag_4",
    "humidity_lag_5",
    "hour_sin",
    "hour_cos",
    "month_sin",
    "month_cos",
};
inline void predictTemperature6H(const float features[TEMPERATURE_FORECAST_FEATURE_COUNT], float outputC[TEMPERATURE_FORECAST_HORIZONS]) {
    static const float intercept[TEMPERATURE_FORECAST_HORIZONS] = {0.262289978f, 0.452617511f, 0.638944918f, 0.896477655f, 0.994026404f, 1.14450701f};
    static const float weights[TEMPERATURE_FORECAST_HORIZONS][TEMPERATURE_FORECAST_FEATURE_COUNT] = {
    {0.435187811f, 0.235876646f, 0.146722004f, 0.0743095721f, 0.0611435367f, 0.0257105348f, 0.000132766989f, 0.00017991829f, 0.00178744552f, -0.000857784441f, -0.000233834474f, 0.000528418334f, 2.62372339f, -0.436226628f, 0.0282831957f, -0.157666308f},
    {0.423529825f, 0.247680119f, 0.134695059f, 0.0881740187f, 0.0424728711f, 0.033678549f, 0.000288016455f, 0.00185621607f, -6.99779337e-05f, -0.000527290322f, 0.000520874002f, -0.00131259726f, 3.82533289f, 0.0213822573f, 0.036502504f, -0.223717942f},
    {0.430227804f, 0.232749687f, 0.146815918f, 0.0684305176f, 0.0493947874f, 0.0341191204f, 0.00196413776f, 2.27353323e-06f, 0.000246929118f, 0.000231786371f, -0.00132262034f, -0.00114429078f, 4.83815632f, 0.778019252f, 0.0437312742f, -0.288323452f},
    {0.418544185f, 0.246632996f, 0.128724338f, 0.0769725755f, 0.0521544692f, 0.0299207889f, 0.000196781979f, 0.000367392739f, 0.00105107387f, -0.00160925754f, -0.00114076022f, -0.000822585412f, 5.63098286f, 1.77711806f, 0.0515974232f, -0.354861719f},
    {0.427326508f, 0.226190511f, 0.135170744f, 0.0788982306f, 0.0473525718f, 0.0296598755f, 0.000444051643f, 0.00109457229f, -0.000891780123f, -0.00146572017f, -0.00093610298f, 0.000529229357f, 6.10751186f, 2.95215653f, 0.0594971377f, -0.417976421f},
    {0.411284835f, 0.235032715f, 0.139777691f, 0.0763609966f, 0.0506714016f, 0.0226626128f, 0.00118696763f, -0.000813198054f, -0.000696794505f, -0.00126389231f, 0.000460593888f, -0.00015817154f, 6.27518313f, 4.22173975f, 0.0675235874f, -0.484769367f}
    };
    for (int h = 0; h < TEMPERATURE_FORECAST_HORIZONS; ++h) {
        float y = intercept[h];
        for (int j = 0; j < TEMPERATURE_FORECAST_FEATURE_COUNT; ++j) y += weights[h][j] * features[j];
        outputC[h] = y;
    }
}
