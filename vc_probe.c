#include <stdio.h>
#include <X11/Xlib.h>
#include <X11/extensions/XSGIvc.h>

int main(void)
{
    Display *display;
    XSGIvcScreenInfo screen_info;
    XSGIvcChannelInfo *channel_info;
    int screen, channel, port, type;
    int opcode, event, error;
    char *monitor;

    display = XOpenDisplay(NULL);
    if (!display) {
        fprintf(stderr, "Cannot open DISPLAY\n");
        return 1;
    }
    if (!XQueryExtension(display, "SGI-VIDEO-CONTROL",
                         &opcode, &event, &error)) {
        fprintf(stderr, "SGI-VIDEO-CONTROL is unavailable\n");
        XCloseDisplay(display);
        return 1;
    }
    screen = DefaultScreen(display);
    if (!XSGIvcQueryVideoScreenInfo(display, screen, &screen_info)) {
        fprintf(stderr, "Cannot query video screen info\n");
        XCloseDisplay(display);
        return 1;
    }
    printf("screen=%d graphics=%s channels=%d flags=0x%lx\n",
           screen, screen_info.graphicsType, screen_info.numChannels,
           screen_info.flags);
    for (channel = 0; channel < screen_info.numChannels; channel++) {
        channel_info = NULL;
        if (!XSGIvcQueryChannelInfo(display, screen, channel, &channel_info)
            || !channel_info) {
            fprintf(stderr, "Cannot query channel %d\n", channel);
            XCloseDisplay(display);
            return 1;
        }
        printf("channel=%d active=%d", channel, channel_info->active);
        if (channel_info->active) {
            printf(" physicalID=%d syncOp=%d blankingOp=%d syncPortCount=%d",
                   channel_info->physicalID, channel_info->syncOp,
                   channel_info->blankingOp, channel_info->syncPortCount);
        }
        putchar('\n');
        if (channel_info->active) {
            for (port = 0; port < channel_info->syncPortCount; port++) {
                XSGIvcChannelSyncInfo *info = &channel_info->syncInfo[port];
                printf("  syncPort=%d types=", info->syncPort);
                for (type = 0; type < info->syncTypeListCount; type++)
                    printf("%s%d", type ? "," : "", info->syncTypeList[type]);
                putchar('\n');
            }
        }
        monitor = NULL;
        if (XSGIvcQueryMonitorName(display, screen, channel, &monitor)
            && monitor) {
            printf("  monitor=%s\n", monitor);
            XFree(monitor);
        } else {
            printf("  monitor query unavailable\n");
        }
        XFree(channel_info);
    }
    XCloseDisplay(display);
    return 0;
}
