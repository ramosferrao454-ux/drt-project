#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/uaccess.h>
#include <linux/device.h>
#include <linux/cdev.h>

#define DEVICE_NAME "UZ_Device"
#define BUF_LEN 256

static int major;
static int open_count = 0;
static char message[BUF_LEN] = "Dispositivo UZ_Device pronto!\n";
static struct class *cls;

static int device_open(struct inode *, struct file *);
static int device_release(struct inode *, struct file *);
static ssize_t device_read(struct file *, char __user *, size_t, loff_t *);
static ssize_t device_write(struct file *, const char __user *, size_t, loff_t *);

static struct file_operations fops = {
    .open = device_open,
    .release = device_release,
    .read = device_read,
    .write = device_write,
};

static int __init uz_init(void)
{
    major = register_chrdev(0, DEVICE_NAME, &fops);
    if (major < 0) {
        pr_alert("Falha ao registrar o dispositivo: %d\n", major);
        return major;
    }

    cls = class_create(THIS_MODULE, DEVICE_NAME);
    device_create(cls, NULL, MKDEV(major, 0), NULL, DEVICE_NAME);

    pr_info("UZ_Device criado com sucesso em /dev/%s, major %d\n", DEVICE_NAME, major);
    return 0;
}

static void __exit uz_exit(void)
{
    device_destroy(cls, MKDEV(major, 0));
    class_destroy(cls);
    unregister_chrdev(major, DEVICE_NAME);
    pr_info("UZ_Device removido do sistema.\n");
}

static int device_open(struct inode *inode, struct file *file)
{
    open_count++;
    pr_info("UZ_Device aberto %d vezes.\n", open_count);
    return 0;
}

static int device_release(struct inode *inode, struct file *file)
{
    pr_info("UZ_Device fechado.\n");
    return 0;
}

static ssize_t device_read(struct file *filp, char __user *buffer, size_t len, loff_t *offset)
{
    int bytes_read = 0;

    if (*offset >= strlen(message))
        return 0;

    while (len && message[*offset]) {
        put_user(message[*offset], buffer++);
        len--;
        (*offset)++;
        bytes_read++;
    }

    pr_info("Leitura concluída: %d bytes\n", bytes_read);
    return bytes_read;
}

static ssize_t device_write(struct file *filp, const char __user *buff, size_t len, loff_t *off)
{
    if (len > BUF_LEN - 1)
        len = BUF_LEN - 1;

    if (copy_from_user(message, buff, len))
        return -EFAULT;

    message[len] = '\0';
    pr_info("Mensagem recebida: %s\n", message);

    return len;
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ramos Ferrao - UNIZAMBEZE");
MODULE_DESCRIPTION("Driver de dispositivo de caractere UZ_Device");

module_init(uz_init);
module_exit(uz_exit);
