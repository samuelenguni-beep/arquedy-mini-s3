#include <cassert>
#include <cerrno>
#include <cstdint>
#include <cstring>
using esp_err_t=int;
constexpr int ESP_OK=0,ESP_ERR_HTTP_CONNECT=0x7002,ESP_ERR_NO_MEM=0x101;
constexpr int ESP_ERR_ESP_TLS_CANNOT_RESOLVE_HOSTNAME=0x8001;
constexpr int ESP_ERR_ESP_TLS_FAILED_CONNECT_TO_HOST=0x8004;
constexpr int ESP_ERR_ESP_TLS_CONNECTION_TIMEOUT=0x8006;
constexpr int MBEDTLS_ERR_X509_CERT_VERIFY_FAILED=-0x2700;
constexpr int MBEDTLS_ERR_SSL_ALLOC_FAILED=-0x7F00;
constexpr int MBEDTLS_ERR_X509_ALLOC_FAILED=-0x2880;
constexpr int MBEDTLS_ERR_SSL_TIMEOUT=-0x6800;
constexpr int MBEDTLS_ERR_X509_FATAL_ERROR=-0x3000;
// ONLINE_REPORT
// ONLINE_ERROR
int main(){
  auto check=[](OpenError err,const char *stage,int code){
    Report report;
    err.describe(report,28674);
    assert(!strcmp(report.stage,stage) && report.code==code);
  };
  check({},"Abrir HTTPS",28674);
  check({0x8001},"Falha DNS",0x8001);
  check({0x8004},"Conexao TCP",0x8004);
  check({0x8006},"Tempo esgotado",0x8006);
  check({0,0,0,ENOMEM},"RAM no HTTPS",ENOMEM);
  check({0,0,0,ETIMEDOUT},"Tempo esgotado",ETIMEDOUT);
  check({0,0,8},"Certificado TLS",8);
  for(int sign=-1;sign<=1;sign+=2){
    check({0,sign*0x3000},"Erro X509",sign*0x3000);
    check({0,sign*0x2700},"Certificado TLS",sign*0x2700);
    check({0,sign*0x7F00},"RAM no HTTPS",sign*0x7F00);
    check({0,sign*0x2880},"RAM no HTTPS",sign*0x2880);
    check({0,sign*0x6800},"Tempo esgotado",sign*0x6800);
  }
}
