
/*
 * chardev.c - A simple Linux character device driver
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/mm.h>
#include <linux/cdev.h>
#include <linux/device.h>

#define DEVICE_NAME "chardev"
#define CLASS_NAME  "chardev_class"

MODULE_LICENSE("GPL");
MODULE_AUTHOR("devthedevil");
MODULE_DESCRIPTION("A simple Linux character device driver");
MODULE_VERSION("1.0");

static int    major_number;
static struct class  *char_class  = NULL;
static struct device *char_device = NULL;

static char buffer[PAGE_SIZE];

static int     device_open(struct inode *inode, struct file *file);
static ssize_t device_read(struct file *file, char __user *buf, size_t lbuf, loff_t *ppos);
static ssize_t device_write(struct file *file, const char __user *buf, size_t lbuf, loff_t *ppos);

static struct file_operations fops = {
    .owner   = THIS_MODULE,
    .open    = device_open,
    .read    = device_read,
    .write   = device_write,
};

static int device_open(struct inode *inode, struct file *file)
{
    pr_info("%s: device opened\n", DEVICE_NAME);
    return 0;
}

static ssize_t device_write(struct file *file,
                            const char __user *buf,
                            size_t lbuf,
                            loff_t *ppos)
{
    int nbytes;

    if (*ppos >= PAGE_SIZE)
        return -ENOSPC;

    if (lbuf > PAGE_SIZE - *ppos)
        lbuf = PAGE_SIZE - *ppos;

    nbytes = lbuf - copy_from_user(buffer + *ppos, buf, lbuf);
    *ppos += nbytes;

    pr_info("%s: received %d bytes from userspace\n", DEVICE_NAME, nbytes);
    return nbytes;
}

static ssize_t device_read(struct file *file,
                           char __user *buf,
                           size_t lbuf,
                           loff_t *ppos)
{
    int maxbytes;
    int bytes_to_do;
    int nbytes;

    if (*ppos >= PAGE_SIZE)
        return 0;

    maxbytes    = PAGE_SIZE - *ppos;
    bytes_to_do = (lbuf < maxbytes) ? lbuf : maxbytes;

    nbytes = bytes_to_do - copy_to_user(buf, buffer + *ppos, bytes_to_do);
    *ppos += nbytes;

    pr_info("%s: sent %d bytes to userspace\n", DEVICE_NAME, nbytes);
    return nbytes;
}

static int __init chardev_init(void)
{
    major_number = register_chrdev(0, DEVICE_NAME, &fops);
    if (major_number < 0) {
        pr_err("%s: failed to register a major number\n", DEVICE_NAME);
        return major_number;
    }
    pr_info("%s: registered with major number %d\n", DEVICE_NAME, major_number);

    char_class = class_create(CLASS_NAME);
    if (IS_ERR(char_class)) {
        unregister_chrdev(major_number, DEVICE_NAME);
        pr_err("%s: failed to register device class\n", DEVICE_NAME);
        return PTR_ERR(char_class);
    }

    char_device = device_create(char_class, NULL,
                                MKDEV(major_number, 0), NULL, DEVICE_NAME);
    if (IS_ERR(char_device)) {
        class_destroy(char_class);
        unregister_chrdev(major_number, DEVICE_NAME);
        pr_err("%s: failed to create the device\n", DEVICE_NAME);
        return PTR_ERR(char_device);
    }

    pr_info("%s: device created at /dev/%s\n", DEVICE_NAME, DEVICE_NAME);
    return 0;
}

static void __exit chardev_exit(void)
{
    device_destroy(char_class, MKDEV(major_number, 0));
    class_destroy(char_class);
    unregister_chrdev(major_number, DEVICE_NAME);
    pr_info("%s: module unloaded\n", DEVICE_NAME);
}

module_init(chardev_init);
module_exit(chardev_exit);

