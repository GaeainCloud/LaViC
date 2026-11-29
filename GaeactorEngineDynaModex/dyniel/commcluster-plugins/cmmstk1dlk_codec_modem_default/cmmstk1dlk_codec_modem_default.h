#ifndef cmmstk1dlk_codec_modem_default_H
#define cmmstk1dlk_codec_modem_default_H

#include "CommClusterPlugins.h"
#include <aff3ct.hpp>

class cmmstk1dlk_codec_modem_default
    : public cmmstk::CommStack1DataLinkBase
    , public cmmstk::CommStack1DataLinkInterface
{
    Q_OBJECT
#if QT_VERSION >= 0x050000
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QGenericPluginFactoryInterface" FILE "cmmstk1dlk_codec_modem_default.json")
#endif // QT_VERSION >= 0x050000
    Q_INTERFACES(cmmstk::CommStack1DataLinkInterface)

public:
    cmmstk1dlk_codec_modem_default(QObject* parent = nullptr);
    virtual ~cmmstk1dlk_codec_modem_default();

    virtual void initialize() override;
    
    cmmstk::CommStack1DataLinkBase* create_plugin(QObject* parent = nullptr) override;

    virtual cmmstk::CommStackEventType process_app2datalink(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics) override;

    virtual cmmstk::CommStackEventType process_datalink2app(cmmstk::CommStackFrameElement* fe,
                                                            cmmstk::CommStackMetrics* metrics) override;

    virtual QString plugin_name() override;


private:

    const QString native_plugin_name_ = "cmmstk1dlk_codec_modem_default";

private:


    struct params
    {
        int   K         = 2048;     // number of information bits
        int   N         = 8192;     // codeword size
        int   fe        = 100;     // number of frame errors
        int   seed      =   0;     // PRNG seed for the AWGN channel
        float ebn0_min  =   0.00f; // minimum SNR value
        float ebn0_max  =  10.01f; // maximum SNR value
        float ebn0_step =   1.00f; // SNR step
        float R;                   // code rate (R=K/N)
    };
    void init_params(params &p);

    struct modules
    {
        std::unique_ptr<aff3ct::module::Source_random<>>          source;
        std::unique_ptr<aff3ct::module::Encoder_repetition_sys<>> encoder;
        std::unique_ptr<aff3ct::module::Modem_BPSK<>>             modem;
        std::unique_ptr<aff3ct::module::Channel_AWGN_LLR<>>       channel;
        std::unique_ptr<aff3ct::module::Decoder_repetition_fast<>> decoder;
        std::unique_ptr<aff3ct::module::Monitor_BFER<>>           monitor;
    };
    void init_modules(const params &p, modules &m);

    struct buffers
    {
        std::vector<int  > ref_bits;
        std::vector<int  > enc_bits;
        std::vector<float> symbols;
        std::vector<float> sigma;
        std::vector<float> noisy_symbols;
        std::vector<float> LLRs;
        std::vector<int  > dec_bits;
    };
    void init_buffers(const params &p, buffers &b);

    struct utils
    {
        std::unique_ptr<aff3ct::tools::Sigma<>>               noise;     // a sigma noise type
        std::vector<std::unique_ptr<aff3ct::tools::Reporter>> reporters; // list of reporters dispayed in the terminal
        std::unique_ptr<aff3ct::tools::Terminal_std>          terminal;  // manage the output text in the terminal
    };
    void init_utils(const modules &m, utils &u);

private:

    params p;
    modules m;
    buffers b;
    utils u;



};





#endif // cmmstk1dlk_codec_modem_default_H
