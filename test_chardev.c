
/*
 * test_chardev.c - Userspace test program for the chardev driver
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#define DEVICE_PATH "/dev/chardev"
#define BUF_SIZE    256

int main(void)
{
    int  fd;
    char write_buf[BUF_SIZE] = "Hello from userspace!";
    char read_buf[BUF_SIZE]  = {0};
    ssize_t bytes;

    fd = open(DEVICE_PATH, O_RDWR);
    if (fd < 0) {
        perror("Failed to open " DEVICE_PATH);
        return EXIT_FAILURE;
    }
    printf("Device %s opened successfully.\n", DEVICE_PATH);

    bytes = write(fd, write_buf, strlen(write_buf));
    if (bytes < 0) {
        perror("write failed");
        close(fd);
        return EXIT_FAILURE;
    }
    printf("Wrote %zd bytes: \"%s\"\n", bytes, write_buf);

    if (lseek(fd, 0, SEEK_SET) < 0) {
        perror("lseek failed");
        close(fd);
        return EXIT_FAILURE;
    }

    bytes = read(fd, read_buf, BUF_SIZE - 1);
    if (bytes < 0) {
        perror("read failed");
        close(fd);
        return EXIT_FAILURE;
    }
    read_buf[bytes] = '\0';
    printf("Read  %zd bytes: \"%s\"\n", bytes, read_buf);

    if (strcmp(write_buf, read_buf) == 0)
        printf("PASS: write/read round-trip verified.\n");
    else
        printf("FAIL: data mismatch.\n");

    close(fd);
    return EXIT_SUCCESS;
}

