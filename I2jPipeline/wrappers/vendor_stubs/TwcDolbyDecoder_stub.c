/* TwcDolbyDecoderApi vendor stub -- NOT vendor code.  Every entry point fails with -1
 * (or does nothing).  Linked only in the VerifyStub configuration so that
 * the TWC wrapper can be built and its export table compared without the
 * proprietary SDK.  See docs/WRAPPERS.md. */
#include "../TwcDolbyDecoderApi/TwcDolbyDecoderApi.h"

int ddpi_udc_addbytes(void *p_udchdl, const char *p_buf, size_t nbytes, int inputidx, size_t *p_bytesconsumed, int *p_timeslicecomplete)
{
    (void)p_udchdl; (void)p_buf; (void)nbytes; (void)inputidx; (void)p_bytesconsumed; (void)p_timeslicecomplete;
    return -1;
}

int ddpi_udc_close(void *p_udchdl)
{
    (void)p_udchdl;
    return -1;
}

int ddpi_udc_closedebug(void *p_udchdl)
{
    (void)p_udchdl;
    return -1;
}

int ddpi_udc_get_licensetype(void *p_udchdl, int *p_licensetype)
{
    (void)p_udchdl; (void)p_licensetype;
    return -1;
}

int ddpi_udc_getframe_mdat(void *p_udchdl, int a1, int a2, void *p_mdat)
{
    (void)p_udchdl; (void)a1; (void)a2; (void)p_mdat;
    return -1;
}

int ddpi_udc_getoutparam(void *p_udchdl, int outidx, int paramid, void *p_value, size_t *p_size)
{
    (void)p_udchdl; (void)outidx; (void)paramid; (void)p_value; (void)p_size;
    return -1;
}

int ddpi_udc_getprocessparam(void *p_udchdl, int paramid, void *p_value, size_t *p_size)
{
    (void)p_udchdl; (void)paramid; (void)p_value; (void)p_size;
    return -1;
}

int ddpi_udc_gettimeslice_mdat(void *p_udchdl, int a1, void *p_mdat)
{
    (void)p_udchdl; (void)a1; (void)p_mdat;
    return -1;
}

int ddpi_udc_open(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl)
{
    (void)p_inparams; (void)p_outputbuffer; (void)p_udchdl;
    return -1;
}

int ddpi_udc_opendebug(const ddpi_udc_query_ip *p_inparams, void *p_outputbuffer, void *p_udchdl)
{
    (void)p_inparams; (void)p_outputbuffer; (void)p_udchdl;
    return -1;
}

int ddpi_udc_processtimeslice(void *p_udchdl, ddpi_udc_pt_op *p_ptop)
{
    (void)p_udchdl; (void)p_ptop;
    return -1;
}

int ddpi_udc_query(ddpi_udc_query_op *p_outparams)
{
    (void)p_outparams;
    return -1;
}

int ddpi_udc_query_mem(const ddpi_udc_query_ip *p_inparams, ddpi_udc_query_mem_op *p_outparams)
{
    (void)p_inparams; (void)p_outparams;
    return -1;
}

int ddpi_udc_set_license(void *p_udchdl, const void *p_license, int a2, int a3)
{
    (void)p_udchdl; (void)p_license; (void)a2; (void)a3;
    return -1;
}

int ddpi_udc_setoutparam(void *p_udchdl, int outidx, int paramid, const void *p_value, size_t size)
{
    (void)p_udchdl; (void)outidx; (void)paramid; (void)p_value; (void)size;
    return -1;
}

int ddpi_udc_setprocessparam(void *p_udchdl, int paramid, const void *p_value, size_t size)
{
    (void)p_udchdl; (void)paramid; (void)p_value; (void)size;
    return -1;
}

