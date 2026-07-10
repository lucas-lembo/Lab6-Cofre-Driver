#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/uaccess.h> 
#include <linux/mutex.h>
#include <linux/slab.h>

#include "cofre_ioctl.h"

#define COFRE_NOME  "cofre"
#define COFRE_MAX   256  



static dev_t cofre_dev;             
static struct cdev cofre_cdev;       
static struct class *cofre_classe;   

static char cofre_buffer[COFRE_MAX]; 
static size_t cofre_len;             
static int cofre_trancado;          
static int cofre_senha;             


static DEFINE_MUTEX(cofre_mutex);


static int cofre_open(struct inode *inode, struct file *file)
{
	pr_info("cofre: aberto (pid=%d)\n", current->pid);
	return 0;
}

static int cofre_release(struct inode *inode, struct file *file)
{
	pr_info("cofre: fechado (pid=%d)\n", current->pid);
	return 0;
}

static ssize_t cofre_read(struct file *file, char __user *buf, size_t len,
			  loff_t *off)
{
	ssize_t ret;

	if (mutex_lock_interruptible(&cofre_mutex))
		return -ERESTARTSYS;

	if (cofre_trancado) {
		ret = -EACCES;        
		goto out;
	}

	if (*off >= cofre_len) {
		ret = 0;             
		goto out;
	}

	if (len > cofre_len - *off)
		len = cofre_len - *off;

	if (copy_to_user(buf, cofre_buffer + *off, len)) {
		ret = -EFAULT;
		goto out;
	}

	*off += len;
	ret = len;
	pr_info("cofre: read de %zd bytes\n", ret);

out:
	mutex_unlock(&cofre_mutex);
	return ret;
}


static ssize_t cofre_write(struct file *file, const char __user *buf,
			   size_t len, loff_t *off)
{
	ssize_t ret;

	if (mutex_lock_interruptible(&cofre_mutex))
		return -ERESTARTSYS;

	if (cofre_trancado) {
		ret = -EACCES;         
		goto out;
	}

	if (len > COFRE_MAX)
		len = COFRE_MAX;

	if (copy_from_user(cofre_buffer, buf, len)) {
		ret = -EFAULT;
		goto out;
	}

	cofre_len = len;
	ret = len;
	pr_info("cofre: write de %zd bytes\n", ret);

out:
	mutex_unlock(&cofre_mutex);
	return ret;
}

static long cofre_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int valor;
	long ret = 0;

	if (mutex_lock_interruptible(&cofre_mutex))
		return -ERESTARTSYS;

	switch (cmd) {
	case COFRE_LOCK:
		if (get_user(valor, (int __user *)arg)) {
			ret = -EFAULT;
			break;
		}
		cofre_senha = valor;
		cofre_trancado = 1;
		pr_info("cofre: TRANCADO\n");
		break;

	case COFRE_UNLOCK:
		if (get_user(valor, (int __user *)arg)) {
			ret = -EFAULT;
			break;
		}
		if (!cofre_trancado) {
			pr_info("cofre: ja estava aberto\n");
			break;
		}
		if (valor != cofre_senha) {
			pr_info("cofre: senha incorreta\n");
			ret = -EACCES;
			break;
		}
		cofre_trancado = 0;
		pr_info("cofre: DESTRANCADO\n");
		break;

	case COFRE_CLEAR:
		if (cofre_trancado) {
			ret = -EACCES;
			break;
		}
		memset(cofre_buffer, 0, COFRE_MAX);
		cofre_len = 0;
		pr_info("cofre: conteudo apagado\n");
		break;

	case COFRE_GET_SIZE:
		valor = (int)cofre_len;
		if (put_user(valor, (int __user *)arg))
			ret = -EFAULT;
		break;

	case COFRE_GET_STATE:
		valor = cofre_trancado;
		if (put_user(valor, (int __user *)arg))
			ret = -EFAULT;
		break;

	default:
		ret = -ENOTTY;
		break;
	}

	mutex_unlock(&cofre_mutex);
	return ret;
}

static const struct file_operations cofre_fops = {
	.owner          = THIS_MODULE,
	.open           = cofre_open,
	.release        = cofre_release,
	.read           = cofre_read,
	.write          = cofre_write,
	.unlocked_ioctl = cofre_ioctl,
	.llseek         = default_llseek,  
};


static int __init cofre_init(void)
{
	int erro;

	erro = alloc_chrdev_region(&cofre_dev, 0, 1, COFRE_NOME);
	if (erro < 0) {
		pr_err("cofre: falha em alloc_chrdev_region (%d)\n", erro);
		return erro;
	}

	cofre_classe = class_create(COFRE_NOME);
	if (IS_ERR(cofre_classe)) {
		erro = PTR_ERR(cofre_classe);
		pr_err("cofre: falha em class_create (%d)\n", erro);
		goto err_class;
	}

	if (IS_ERR(device_create(cofre_classe, NULL, cofre_dev, NULL,
				 COFRE_NOME))) {
		erro = PTR_ERR(cofre_classe);
		pr_err("cofre: falha em device_create\n");
		goto err_device;
	}

	cdev_init(&cofre_cdev, &cofre_fops);
	cofre_cdev.owner = THIS_MODULE;
	erro = cdev_add(&cofre_cdev, cofre_dev, 1);
	if (erro < 0) {
		pr_err("cofre: falha em cdev_add (%d)\n", erro);
		goto err_cdev;
	}

	pr_info("cofre: carregado (major=%d, minor=%d) -> /dev/%s\n",
		MAJOR(cofre_dev), MINOR(cofre_dev), COFRE_NOME);
	return 0;

err_cdev:
	device_destroy(cofre_classe, cofre_dev);
err_device:
	class_destroy(cofre_classe);
err_class:
	unregister_chrdev_region(cofre_dev, 1);
	return erro;
}

static void __exit cofre_exit(void)
{
	cdev_del(&cofre_cdev);
	device_destroy(cofre_classe, cofre_dev);
	class_destroy(cofre_classe);
	unregister_chrdev_region(cofre_dev, 1);
	pr_info("cofre: descarregado\n");
}

module_init(cofre_init);
module_exit(cofre_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Lucas - Atividade 3 SO");
MODULE_DESCRIPTION("Pseudo device driver 'Cofre de Segredos' com buffer e ioctl");
MODULE_VERSION("1.0");
