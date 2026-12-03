#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/mman.h>

#define DEV_PATH "/dev/simplebuf"
#define BUF_SIZE 128

static int passed = 0;
static int failed = 0;

static void report(const char *id, const char *name, int ok){
    if(ok){
        printf("%-4s %-24s : PASSED\n", id, name);
        passed++;
    }
    else {
        printf("%-4s %-24s : FAILED\n", id, name);
        failed++;
    }
}

int main(){
    int fd;
    ssize_t ret;
    off_t pos;
    char buf[BUF_SIZE + 32];
    char out[BUF_SIZE + 32];

    //T01: Đọc khi bộ đệm rỗng
    fd = open(DEV_PATH, O_RDWR);
    if(fd < 0) {
        perror("open error");
        return 1;
    }
    ret = read(fd, buf, 10);
    report("T01", "Empty buffer read", ret == 0);
    close(fd);

    //T02: Đọc/ghi count = 0
    fd = open(DEV_PATH, O_RDWR);
    if(fd < 0) {
        perror("open error");
        return 1;  
    }
    int t02 = (write(fd, buf, 0) == 0) && (read(fd, buf, 0) == 0);
    report("T02", "Read/write count = 0", t02);
    close(fd);

    //T03: Ghi và đọc lại 10 byte
    fd = open(DEV_PATH, O_RDWR);
    if(fd < 0) {
        perror("open error");
        return 1;
    }
    const char *test_data = "ABCDEFGHIJ";
    int t03 = (write(fd, test_data, 10) == 10);
    close(fd);

    fd = open(DEV_PATH, O_RDWR);
    if(fd < 0) {
        perror("open error");
        return 1;
    }
    ret = read(fd, out, 10);
    t03 = t03 && (ret == 10) && (memcmp(out, test_data, 10) == 0);
    report("T03", "Basic read/write", t03);
    close(fd);

    //T04: Đọc nhiều lần trên cùng fd
    fd = open(DEV_PATH, O_RDONLY);
    int t04 = 1;
    t04 = t04 && (read(fd, buf, 4) == 4) && (memcmp(buf, "ABCD", 4) == 0);
    t04 = t04 && (read(fd, buf, 4) == 4) && (memcmp(buf, "EFGH", 4) == 0);
    t04 = t04 && (read(fd, buf, 4) == 2) && (memcmp(buf, "IJ", 2) == 0);
    t04 = t04 && (read(fd, buf, 4) == 0);
    report("T04", "Repeated reads", t04);
    close(fd);

    // T08: llseek (SEEK_SET, SEEK_CUR, SEEK_END) 
    fd = open(DEV_PATH, O_RDWR);
    int t08 = 1;
    t08 = t08 && (lseek(fd, 4, SEEK_SET) == 4) && (read(fd, buf, 3) == 3) && (memcmp(buf, "EFG", 3) == 0);
    t08 = t08 && (lseek(fd, -2, SEEK_CUR) == 5) && (read(fd, buf, 2) == 2) && (memcmp(buf, "FG", 2) == 0);
    t08 = t08 && (lseek(fd, -3, SEEK_END) == 7) && (read(fd, buf, 3) == 3) && (memcmp(buf, "HIJ", 3) == 0);
    report("T08", "llseek operations", t08);

    // T09: Seek không hợp lệ -> -1, EINVAL, giữ nguyên offset
    pos = lseek(fd, 0, SEEK_CUR);
    int t09 = 1;
    errno = 0;
    t09 = t09 && (lseek(fd, -1, SEEK_SET) == -1) && (errno == EINVAL) && (lseek(fd, 0, SEEK_CUR) == pos);
    errno = 0;
    t09 = t09 && (lseek(fd, 11, SEEK_SET) == -1) && (errno == EINVAL) && (lseek(fd, 0, SEEK_CUR) == pos);
    errno = 0;
    t09 = t09 && (lseek(fd, 1, SEEK_END) == -1) && (errno == EINVAL) && (lseek(fd, 0, SEEK_CUR) == pos);
    report("T09", "Invalid seek", t09);
    close(fd);

    /* T10: Invalid user pointer -> -1, EFAULT, offset không đổi */
    void *bad_ptr = mmap(NULL, 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    int t10 = (bad_ptr != MAP_FAILED);
    if (t10) {
        fd = open(DEV_PATH, O_RDWR); 
        errno = 0;
        t10 = t10 && (write(fd, bad_ptr, 4) == -1) && (errno == EFAULT) && (lseek(fd, 0, SEEK_CUR) == 0);
        errno = 0;
        t10 = t10 && (read(fd, bad_ptr, 4) == -1) && (errno == EFAULT) && (lseek(fd, 0, SEEK_CUR) == 0);
        close(fd);
        munmap(bad_ptr, 4096);
    }
    report("T10", "Invalid user pointer", t10);

    //T05: Ghi 128 byte từ offset 0
    for(int i = 0; i < BUF_SIZE; i++){
        out[i] = (char) (i & 0xFF);
    }
    fd = open(DEV_PATH, O_RDWR);
    int t05 = (write(fd, out, BUF_SIZE) == BUF_SIZE);
    t05 = t05 && (lseek(fd, 0, SEEK_SET) == 0) && (read(fd, buf, BUF_SIZE) == BUF_SIZE) && (memcmp(buf, out, BUF_SIZE) == 0);
    report("T05", "Write 128 bytes", t05);
    close(fd);

    //T06, T07: ghi 150 byte và trả về 128, ghi tiếp thêm 1 byte tại offset 128 trả về -ENOSPC
    memset(out, 'Z', 150);
    fd = open(DEV_PATH, O_RDWR);
    if(fd < 0) {
        perror("open error");
        return 1;
    }
    ret = write(fd, out, 150);
    report("T06", "Oversized write", ret == BUF_SIZE);

    errno = 0;
    ret = write(fd, "X", 1);
    report("T07", "Full buffer error", (ret == -1) && (errno == ENOSPC));
    close(fd);

    // T11: Mở/đóng nhiều lần, dữ liệu không mất 
    int t11 = 1;
    for (int i = 0; i < 5; i++) {
        fd = open(DEV_PATH, O_RDONLY);
        if (fd < 0) { t11 = 0; break; }
        close(fd);
    }
    fd = open(DEV_PATH, O_RDONLY);
    t11 = t11 && (fd >= 0) && (read(fd, buf, BUF_SIZE) == BUF_SIZE) && (memcmp(buf, out, BUF_SIZE) == 0);
    if (fd >= 0) close(fd);
    report("T11", "Repeated open/close", t11);
    printf("Summary: %d passed, %d failed\n", passed, failed);
    return (failed == 0) ? 0 : 1;
}