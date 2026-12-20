import os
import shutil

def on_post_build(config):
    site_dir = config['site_dir']
    root_sitemap = os.path.join(site_dir, 'sitemap.xml')
    if not os.path.exists(root_sitemap):
        return
    root_gz = os.path.join(site_dir, 'sitemap.xml.gz')
    for locale in ('pt', 'es'):
        locale_dir = os.path.join(site_dir, locale)
        if os.path.exists(locale_dir):
            shutil.copyfile(root_sitemap, os.path.join(locale_dir, 'sitemap.xml'))
            if os.path.exists(root_gz):
                shutil.copyfile(root_gz, os.path.join(locale_dir, 'sitemap.xml.gz'))
