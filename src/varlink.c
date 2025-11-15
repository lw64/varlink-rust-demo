#include <malloc.h>
#include <systemd/sd-varlink.h>
#include <systemd/sd-varlink-idl.h>

#define _cleanup_(x) __attribute__((__cleanup__(x)))
static inline void freep(void *p)
{
  free(*(void **)p);
}
#define _cleanup_free_ _cleanup_(freep)

SD_VARLINK_DEFINE_ENUM_TYPE(
  RemoteType,
  SD_VARLINK_FIELD_COMMENT("Raw binary disk images, typically in a GPT envelope"),
  SD_VARLINK_DEFINE_ENUM_VALUE(raw),
  SD_VARLINK_FIELD_COMMENT("A tarball, optionally compressed"),
  SD_VARLINK_DEFINE_ENUM_VALUE(tar));


static SD_VARLINK_DEFINE_STRUCT_TYPE(
  PullInstance,
  SD_VARLINK_FIELD_COMMENT("Version of the instance"),
  SD_VARLINK_DEFINE_FIELD(version, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("Directory containing the cache of the instance when it was downloaded"),
  SD_VARLINK_DEFINE_FIELD(cacheDirectory, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("Location of the instance"),
  SD_VARLINK_DEFINE_FIELD(location, SD_VARLINK_STRING, 0));

static SD_VARLINK_DEFINE_METHOD(
  Pull,
  SD_VARLINK_FIELD_COMMENT("Version to download"),
  SD_VARLINK_DEFINE_INPUT(version, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("Download mode"),
  SD_VARLINK_DEFINE_INPUT_BY_TYPE(mode, RemoteType, 0),
  SD_VARLINK_FIELD_COMMENT("Sync files after download"),
  SD_VARLINK_DEFINE_INPUT(fsync, SD_VARLINK_BOOL, 0),
  SD_VARLINK_FIELD_COMMENT("Checksum of downloaded image"),
  SD_VARLINK_DEFINE_INPUT(checksum, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("URL to download from"),
  SD_VARLINK_DEFINE_INPUT(source, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("Destination for download"),
  SD_VARLINK_DEFINE_INPUT(destination, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("Cache directory"),
  SD_VARLINK_DEFINE_INPUT(cacheDirectory, SD_VARLINK_STRING, 0),
  SD_VARLINK_FIELD_COMMENT("Instances to use for delta updating"),
  SD_VARLINK_DEFINE_INPUT_BY_TYPE(instances, PullInstance, SD_VARLINK_ARRAY),
  SD_VARLINK_FIELD_COMMENT("start offset for data in destination"),
  SD_VARLINK_DEFINE_INPUT(offset, SD_VARLINK_INT, SD_VARLINK_NULLABLE),
  SD_VARLINK_FIELD_COMMENT("Maximum size of written data"),
  SD_VARLINK_DEFINE_INPUT(maxSize, SD_VARLINK_INT, SD_VARLINK_NULLABLE),
  SD_VARLINK_FIELD_COMMENT("Create subvolume for target"),
  SD_VARLINK_DEFINE_INPUT(subvolume, SD_VARLINK_BOOL, SD_VARLINK_NULLABLE));

static SD_VARLINK_DEFINE_ERROR(InvalidParameter);
static SD_VARLINK_DEFINE_ERROR(PullError);

SD_VARLINK_DEFINE_INTERFACE(
  io_systemd_PullWorker,
  "io.systemd.PullWorker",
  SD_VARLINK_INTERFACE_COMMENT("An interface for downloading disk images"),
  SD_VARLINK_SYMBOL_COMMENT("Download mode"),
  &vl_type_RemoteType,
  SD_VARLINK_SYMBOL_COMMENT("Instance to use for delta updates"),
  &vl_type_PullInstance,
  SD_VARLINK_SYMBOL_COMMENT("Downloads a disk image"),
  &vl_method_Pull,
  SD_VARLINK_SYMBOL_COMMENT("A parameter is invalid"),
  &vl_error_InvalidParameter,
  SD_VARLINK_SYMBOL_COMMENT("An error occured while pulling the download"),
  &vl_error_PullError);

extern int log_error_errno(int, const char *);
extern int pull_rust(const char *parameters);

static int vl_method_pull(sd_varlink *link, sd_json_variant *parameters, sd_varlink_method_flags_t flags, void *userdata) {
  _cleanup_free_ char *formatted_json = NULL;

  int r = sd_json_variant_format(parameters, 0, &formatted_json);
  if (r < 0)
    return log_error_errno (r, "Failed to format json: %m");

  r = pull_rust(formatted_json);
  if (r < 0)
    return sd_varlink_error(link, "io.systemd.PullWorker.PullError", NULL);

  return sd_varlink_reply(link, NULL);
}

int vl_server(void) {
  _cleanup_(sd_varlink_server_unrefp) sd_varlink_server *varlink_server = NULL;
  int r;

  r = sd_varlink_server_new(&varlink_server, SD_VARLINK_SERVER_ROOT_ONLY);
  if (r < 0)
    return log_error_errno(r, "Failed to allocate Varlink server: %m");

  r = sd_varlink_server_add_interface(varlink_server, &vl_interface_io_systemd_PullWorker);
  if (r < 0)
    return log_error_errno(r, "Failed to add Varlink interface: %m");

  r = sd_varlink_server_bind_method(varlink_server, "io.systemd.PullWorker.Pull", vl_method_pull);
  if (r < 0)
    return log_error_errno(r, "Failed to bind Varlink method: %m");

  r = sd_varlink_server_loop_auto(varlink_server);
  if (r < 0)
    return log_error_errno(r, "Failed to run Varlink event loop: %m");

  return 0;
}
