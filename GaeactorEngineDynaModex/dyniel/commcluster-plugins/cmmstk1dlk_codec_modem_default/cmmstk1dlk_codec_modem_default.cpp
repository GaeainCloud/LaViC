#include "cmmstk1dlk_codec_modem_default.h"
#include "CommClusterCommon.h"
#include "loghelper.h"

cmmstk1dlk_codec_modem_default::cmmstk1dlk_codec_modem_default(QObject *parent)
    : cmmstk::CommStack1DataLinkBase(parent)
{
    load_config_from_json(this->plugin_name());
}

cmmstk1dlk_codec_modem_default::~cmmstk1dlk_codec_modem_default()
{
}

void cmmstk1dlk_codec_modem_default::initialize()
{
    auto vK = 0; //infobits;
    this->get("K", vK, 2048);
    p.K = vK;
    p.N = vK * 4;

    init_params (p   ); // create and initialize the parameters defined by the user
    init_modules(p, m); // create and initialize the modules
    init_buffers(p, b); // create and initialize the buffers required by the modules
    init_utils  (m, u); // create and initialize the utils

    // monitor requires to be reset
    m.monitor->reset();

}

cmmstk::CommStack1DataLinkBase *cmmstk1dlk_codec_modem_default::create_plugin(QObject *parent)
{
    cmmstk1dlk_codec_modem_default* t(new cmmstk1dlk_codec_modem_default(parent));
    return t;
}

cmmstk::CommStackEventType cmmstk1dlk_codec_modem_default::process_app2datalink(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    // 使用信噪比更新当前的数据标差
    const auto ebn0 = fe->sinr;
    const auto esn0 = aff3ct::tools::ebn0_to_esn0(fe->sinr, p.R);
    std::fill(b.sigma.begin(), b.sigma.end(), aff3ct::tools::esn0_to_sigma(esn0));


//    std::stringstream ss;
//    ss<<" ----cmmstk1dlk_codec_modem_default----- "<<" snr "<<fe->snr<<" sinr "<<fe->sinr<<"\n";
//    TRACE_LOG_PRINT_EX2(ss)
//    ///////////////////////////////////////////////////////////////////////////////////////////////


    // 将标差更新到噪声数据包中
    u.noise->set_values(b.sigma[0], ebn0, esn0);

    // 将原始bit报文刷新到参考比特包中
    cmmstk::CommClusterCommon::intbits_copy(fe->ref_bits, b.ref_bits);

    m.encoder->encode      (         b.ref_bits,      b.enc_bits     );
    m.modem  ->modulate    (         b.enc_bits,      b.symbols);

    // 将参考bit包拷贝回到协议单元
    cmmstk::CommClusterCommon::floatbits_copy(b.symbols, fe->ref_symbols);

    return cmmstk::CommStackNoError;
}

cmmstk::CommStackEventType cmmstk1dlk_codec_modem_default::process_datalink2app(cmmstk::CommStackFrameElement *fe, cmmstk::CommStackMetrics *metrics)
{
    // 使用信噪比更新当前的数据标差
    const auto ebn0 = fe->sinr;
    const auto esn0 = aff3ct::tools::ebn0_to_esn0(fe->sinr, p.R);
    std::fill(b.sigma.begin(), b.sigma.end(), aff3ct::tools::esn0_to_sigma(esn0));

    // 将标差更新到噪声数据包中
    u.noise->set_values(b.sigma[0], ebn0, esn0);

    // 将原始symbols报文刷新到参考比特包中
    cmmstk::CommClusterCommon::floatbits_copy(fe->ref_symbols, b.symbols);
    cmmstk::CommClusterCommon::intbits_copy(fe->ref_bits, b.ref_bits);

    m.channel->add_noise   (b.sigma, b.symbols,       b.noisy_symbols);
    m.modem  ->demodulate  (b.sigma, b.noisy_symbols, b.LLRs         );
    m.decoder->decode_siho (         b.LLRs,          b.dec_bits     );
    m.monitor->check_errors(         b.dec_bits,      b.ref_bits     );

    // 将解包数据拷贝回到协议单元中
    cmmstk::CommClusterCommon::intbits_copy(b.dec_bits, fe->ref_bits);

    // TODO: transfer the data back to gaeactorhub
//    auto ber = m.monitor->get_ber();
//    auto fer = m.monitor->get_fer();
//    fe->ber = m.monitor->get_ber();
//    fe->fer = m.monitor->get_fer();

    q->enqueue(b.dec_bits, b.ref_bits,fe->ref_bits.size());
    fe->ber = q->compute_ber();
    fe->fer = q->compute_fer();


    return cmmstk::CommStackNoError;
}

QString cmmstk1dlk_codec_modem_default::plugin_name()
{
    return native_plugin_name_;
}


void cmmstk1dlk_codec_modem_default::init_params(params &p)
{
    p.R = (float)p.K / (float)p.N;
//    std::cout << "# * Simulation parameters: "              << std::endl;
//    std::cout << "#    ** Frame errors   = " << p.fe        << std::endl;
//    std::cout << "#    ** Noise seed     = " << p.seed      << std::endl;
//    std::cout << "#    ** Info. bits (K) = " << p.K         << std::endl;
//    std::cout << "#    ** Frame size (N) = " << p.N         << std::endl;
//    std::cout << "#    ** Code rate  (R) = " << p.R         << std::endl;
//    std::cout << "#    ** SNR min   (dB) = " << p.ebn0_min  << std::endl;
//    std::cout << "#    ** SNR max   (dB) = " << p.ebn0_max  << std::endl;
//    std::cout << "#    ** SNR step  (dB) = " << p.ebn0_step << std::endl;
//    std::cout << "#"                                        << std::endl;
}

void cmmstk1dlk_codec_modem_default::init_modules(const params &p, modules &m)
{
    m.source  = std::unique_ptr<aff3ct::module::Source_random         <>>(new aff3ct::module::Source_random         <>(p.K      ));
    m.encoder = std::unique_ptr<aff3ct::module::Encoder_repetition_sys<>>(new aff3ct::module::Encoder_repetition_sys<>(p.K, p.N ));
    m.modem   = std::unique_ptr<aff3ct::module::Modem_BPSK            <>>(new aff3ct::module::Modem_BPSK            <>(p.N      ));
    m.channel = std::unique_ptr<aff3ct::module::Channel_AWGN_LLR      <>>(new aff3ct::module::Channel_AWGN_LLR      <>(p.N      ));
    m.decoder = std::unique_ptr<aff3ct::module::Decoder_repetition_fast<>>(new aff3ct::module::Decoder_repetition_fast<>(p.K, p.N ));
    m.monitor = std::unique_ptr<aff3ct::module::Monitor_BFER          <>>(new aff3ct::module::Monitor_BFER          <>(p.K, p.fe));
    m.channel->set_seed(p.seed);
};

void cmmstk1dlk_codec_modem_default::init_buffers(const params &p, buffers &b)
{
    b.ref_bits      = std::vector<int  >(p.K);
    b.enc_bits      = std::vector<int  >(p.N);
    b.symbols       = std::vector<float>(p.N);
    b.sigma         = std::vector<float>(  1);
    b.noisy_symbols = std::vector<float>(p.N);
    b.LLRs          = std::vector<float>(p.N);
    b.dec_bits      = std::vector<int  >(p.K);
}

void cmmstk1dlk_codec_modem_default::init_utils(const modules &m, utils &u)
{
    // create a sigma noise type
    u.noise = std::unique_ptr<aff3ct::tools::Sigma<>>(new aff3ct::tools::Sigma<>());
    // report the noise values (Es/N0 and Eb/N0)
    u.reporters.push_back(std::unique_ptr<aff3ct::tools::Reporter>(new aff3ct::tools::Reporter_noise<>(*u.noise)));
    // report the bit/frame error rates
    u.reporters.push_back(std::unique_ptr<aff3ct::tools::Reporter>(new aff3ct::tools::Reporter_BFER<>(*m.monitor)));
    // report the simulation throughputs
    u.reporters.push_back(std::unique_ptr<aff3ct::tools::Reporter>(new aff3ct::tools::Reporter_throughput<>(*m.monitor)));
    // create a terminal that will display the collected data from the reporters
    u.terminal = std::unique_ptr<aff3ct::tools::Terminal_std>(new aff3ct::tools::Terminal_std(u.reporters));
}



