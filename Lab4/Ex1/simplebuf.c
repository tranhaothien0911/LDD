#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/errno.h>

//Khai báo thông tin cho module
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Trinh Quang Sang");
MODULE_DESCRIPTION("Simple buffer module");

static int major_number;

#define BUFFER_SIZE 128
static char device_buffer[BUFFER_SIZE];
static size_t data_size = 0;

//Callback được VFS gọi khi user space gọi system call open()
static int simplebuf_open(struct inode *inode, struct file  *file){
    pr_info("simplebuf: opened\n");
    return 0;
}


//Callback được VFS gọi khi user space gọi system call close()
static int simplebuf_release(struct inode *inode, struct file *file){
    pr_info("simplebuf: released\n");
    return 0;
}

//Callback được VFS gọi khi user space gọi system call write()
static ssize_t simplebuf_write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos){
    size_t available;
    size_t not_copied;
    size_t copied;

    //Kiểm tra điều kiện đầu vào
    if(count == 0){
        return 0;
    }

    //Kiểm tra vị trí con trỏ file
    if(*ppos < 0 || *ppos > (loff_t)BUFFER_SIZE){
        return -EINVAL;
    }

    //Kiểm tra xem còn đủ dung lượng để ghi dữ liệu hay không
    if(*ppos == (loff_t)BUFFER_SIZE){
        return -ENOSPC;
    }

    available = BUFFER_SIZE - (size_t)*ppos;

    //Nếu số byte cần ghi lớn hơn dung lượng còn lại, chỉ ghi tối đa dung lượng còn lại
    if(count > available){
        count = available;
    }

    //Ghi dữ liệu từ user space vào device buffer
    not_copied = copy_from_user(device_buffer + *ppos, buf, count);
    copied = count - not_copied;
    if(copied == 0){
        return -EFAULT;
    }

    //Cập nhật vị trí con trỏ file và kích thước dữ liệu đã ghi
    *ppos += copied;
    if(*ppos > (loff_t)data_size){
        data_size = *ppos;
    }
    return copied;
}

//Callback được VFS gọi khi user space gọi system call read()
static ssize_t simplebuf_read(struct file *filp, char __user *buf, size_t count, loff_t *ppos){
    size_t available;
    size_t not_copied;
    size_t copied;

    //Kiểm tra điều kiện đầu vào
    if(count == 0){
        return 0;
    }
    //Kiểm tra vị trí con trỏ file
    if(*ppos < 0 || *ppos > (loff_t)BUFFER_SIZE){
        return -EINVAL;
    }
    //Kiểm tra xem còn dữ liệu để đọc hay không
    if(*ppos >= (loff_t)data_size){
        return 0;
    }

    //Nếu số byte cần đọc lớn hơn dữ liệu còn lại, chỉ đọc tối đa dữ liệu còn lại
    available = data_size - (size_t)*ppos;
    if(count > available){
        count = available;
    }

    //Đọc dữ liệu từ device buffer vào user space
    not_copied = copy_to_user(buf, device_buffer + *ppos, count);
    copied = count - not_copied;
    if(copied == 0){
        return -EFAULT;
    }
    //Cập nhật vị trí con trỏ file
    *ppos += copied;
    return copied;
}

//Callback được VFS gọi khi user space gọi system call lseek()
static loff_t simplebuf_llseek(struct file *filp, loff_t offset, int whence){
    loff_t base;
    loff_t new_pos;

    //Xác định vị trí cơ sở dựa trên tham số whence
    switch(whence){
        case SEEK_SET:
            base = 0;
            break;
        case SEEK_CUR:
            base = filp->f_pos;
            break;
        case SEEK_END:
            base = data_size;
            break;
        default: 
            return -EINVAL;
    }

    //Kiểm tra xem offset có hợp lệ hay không
    if(offset < -base || offset > (loff_t) data_size - base){
        return -EINVAL;
    }

    //Cập nhật vị trí con trỏ file
    new_pos = base + offset;
    filp->f_pos = new_pos;
    return new_pos;
}

//Cấu trúc ánh xạ các system call từ VFS tới các hàm xử lý tương ứng
static const struct file_operations simplebuf_fops = {
    .owner = THIS_MODULE,
    .open = simplebuf_open,
    .write = simplebuf_write,
    .read = simplebuf_read,
    .llseek = simplebuf_llseek,
    .release = simplebuf_release,
};

//Hàm khởi tạo module
static int __init simplebuf_init(void){
    //Đăng ký character device với VFS, kernel sẽ cấp một major number
    int ret = register_chrdev(0, "simplebuf", &simplebuf_fops);
    if(ret < 0){
        pr_err("simplebuf: registration failed\n");
        return ret; //Trả về mã lỗi nếu đăng ký thất bại
    }

    major_number = ret; //Lưu lại major number
    pr_info("simplebuf: registation succesful, major = %d\n", ret);
    return 0;
}

//Hàm gỡ module
static void __exit simplebuf_exit(void){
    //Hủy đăng ký character device với VFS và giải phóng major_number
    unregister_chrdev(major_number, "simplebuf");
    pr_info("simplebuf: unregistration succesful\n");
}

//Đăng ký entry và exit
module_init(simplebuf_init);
module_exit(simplebuf_exit);