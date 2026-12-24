/* TwcDolbyEncoderApi vendor stub -- NOT vendor code.  Every entry point fails with -1
 * (or does nothing).  Linked only in the VerifyStub configuration so that
 * the TWC wrapper can be built and its export table compared without the
 * proprietary SDK.  See docs/WRAPPERS.md. */
#include "../TwcDolbyEncoderApi/TwcDolbyEncoderApi.h"

int ddpi_enc_close(enc_instance *p_enc)
{
    (void)p_enc;
    return -1;
}

int ddpi_enc_getdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5)
{
    (void)p_enc; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return -1;
}

int ddpi_enc_getparams(enc_instance *p_enc, int pgm, int nparams, ddpi_enc_param *p_params)
{
    (void)p_enc; (void)pgm; (void)nparams; (void)p_params;
    return -1;
}

int ddpi_enc_open(enc_instance **pp_enc, const ddpi_enc_static_params *p_static, ddpi_enc_memory_pool *p_pool, twc_ddpi_enc_errcb p_errcb, void *p_cbdata)
{
    (void)pp_enc; (void)p_static; (void)p_pool; (void)p_errcb; (void)p_cbdata;
    return -1;
}

int ddpi_enc_process(enc_instance *p_enc, const ddpi_enc_process_ip *p_ip, ddpi_enc_process_op *p_op)
{
    (void)p_enc; (void)p_ip; (void)p_op;
    return -1;
}

int ddpi_enc_query(ddpi_enc_query_op *p_op)
{
    (void)p_op;
    return -1;
}

int ddpi_enc_querymem(const ddpi_enc_static_params *p_static, ddpi_enc_querymem_op *p_op)
{
    (void)p_static; (void)p_op;
    return -1;
}

int ddpi_enc_setdata(enc_instance *p_enc, int a1, int a2, int a3, int a4, int a5)
{
    (void)p_enc; (void)a1; (void)a2; (void)a3; (void)a4; (void)a5;
    return -1;
}

int ddpi_enc_setparams(enc_instance *p_enc, int pgm, int nparams, const ddpi_enc_param *p_params)
{
    (void)p_enc; (void)pgm; (void)nparams; (void)p_params;
    return -1;
}

